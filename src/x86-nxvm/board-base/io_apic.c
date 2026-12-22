#include "lib/types/memory_interface.h"
#include "x86-nxvm/board-base/io_apic.h"
#include "x86-core-base/machine/interrupt_interface.h"

#define IOAPIC_PINS 24u
#define IOAPIC_MASK 0x10000u
#define IOAPIC_LEVEL 0x8000u
#define IOAPIC_REMOTE 0x4000u

typedef struct redirection {
    lib_u32 low;
    lib_u32 high;
    lib_u8 in_service;
} redirection;

struct io_apic {
    redirection pin[IOAPIC_PINS];
    lib_u32 asserted;
    lib_u32 pending;
    lib_u32 id;
    lib_u8 select;
    lib_u8 index;
    lib_bool isolated;
};

void x86_nxvm_io_apic_reset(struct io_apic *io)
{
    const lib_u32 levels = io->asserted;
    *io = (struct io_apic){.id = 1u << 24, .asserted = levels};
    for (lib_size i = 0; i < IOAPIC_PINS; ++i) io->pin[i].low = IOAPIC_MASK;
}

/* Board input is the resolved logical assertion, independent of wire
 * polarity. ISA timer goes to INTIN2. No device owns cascade IRQ2. */
void x86_nxvm_io_apic_line(struct io_apic *io, lib_u8 irq, lib_bool high)
{
    const lib_u8 pin = irq == 0u ? 2u : irq;
    const lib_u32 bit = 1u << pin;
    const redirection *route = &io->pin[pin];
    if (high) {
        io->asserted |= bit;
        if (!(route->low & IOAPIC_MASK) && !route->in_service) io->pending |= bit;
    } else {
        io->asserted &= ~bit;
        if (route->low & IOAPIC_LEVEL) io->pending &= ~bit;
    }
}

static void refresh_level(struct io_apic *io, lib_u32 pin)
{
    const redirection *route = &io->pin[pin];
    const lib_u32 bit = 1u << pin;
    if ((route->low & (IOAPIC_LEVEL | IOAPIC_MASK)) == IOAPIC_LEVEL &&
            !route->in_service && (io->asserted & bit))
        io->pending |= bit;
}

static lib_bool take(void *owner, x86_core_machine_interrupt_message *message)
{
    struct io_apic *io = owner;
    if (!io->pending) return LIB_FALSE;
    for (lib_u32 pin = 0; pin < IOAPIC_PINS; ++pin) {
        const lib_u32 bit = 1u << pin;
        if (!(io->pending & bit)) continue;
        redirection *route = &io->pin[pin];
        io->pending &= ~bit;
        *message = (x86_core_machine_interrupt_message){
            .vector = (lib_u8)route->low, .destination = (lib_u8)(route->high >> 24),
            .logical = (route->low & 0x800u) != 0u,
            .lowest_priority = (route->low & 0x100u) != 0u,
            .level = (route->low & IOAPIC_LEVEL) != 0u
        };
        if (message->level) route->in_service = message->vector;
        return LIB_TRUE;
    }
    return LIB_FALSE;
}

static void eoi(void *owner, lib_u8 vector)
{
    struct io_apic *io = owner;
    for (lib_u32 pin = 0; pin < IOAPIC_PINS; ++pin) {
        if (io->pin[pin].in_service != vector) continue;
        io->pin[pin].in_service = 0u;
        refresh_level(io, pin);
    }
}

static lib_u32 read_register(const struct io_apic *io)
{
    if (io->select == 1u) return ((IOAPIC_PINS - 1u) << 16) | 0x11u;
    if (io->select == 0u || io->select == 2u) return io->id;
    const lib_u32 pin = (io->select - 0x10u) / 2u;
    if (pin >= IOAPIC_PINS) return 0u;
    const redirection *route = &io->pin[pin];
    if (io->select & 1u) return route->high;
    return route->low | (route->in_service ? IOAPIC_REMOTE : 0u);
}

/* Fixed and lowest priority only. The local controller resolves destinations. */
static lib_status write_register(struct io_apic *io, lib_u32 value)
{
    if (io->select == 0u) io->id = value & 0x0f000000u;
    const lib_u32 pin = (io->select - 0x10u) / 2u;
    if (pin >= IOAPIC_PINS) return LIB_STATUS_OK;
    redirection *route = &io->pin[pin];
    const lib_bool upper = (io->select & 1u) != 0u;
    const lib_u32 high = upper ? value & 0xff000000u : route->high;
    const lib_u32 low = upper ? route->low : value & 0x1afffu;
    if (!(low & IOAPIC_MASK)) {
        if ((low & 0x700u) > 0x100u || (low & 0xffu) < 16u)
            return LIB_STATUS_UNSUPPORTED;
    }
    if ((low & IOAPIC_MASK) || ((low ^ route->low) & IOAPIC_LEVEL))
        io->pending &= ~(1u << pin);
    route->low = low;
    route->high = high;
    refresh_level(io, pin);
    return LIB_STATUS_OK;
}

static lib_status query(void *owner, lib_u32 address, lib_uptr bytes,
    x86_core_machine_memory_access access)
{
    (void)owner;
    (void)access;
    const lib_u32 offset = address & 4095u;
    return bytes == 4u && (offset == 0u || offset == 16u) ?
        LIB_STATUS_OK : LIB_STATUS_UNSUPPORTED;
}

static lib_status read_mmio(void *owner, lib_u32 address, lib_uptr dest,
    lib_uptr bytes, lib_bool observe)
{
    (void)observe;
    const struct io_apic *io = owner;
    const lib_u32 value = (address & 16u) ? read_register(io) : io->select;
    lib_memory_copy(lib_uptr_to_pointer(dest), &value, bytes);
    return LIB_STATUS_OK;
}

static lib_status write_mmio(void *owner, lib_u32 address, lib_uptr source, lib_uptr bytes)
{
    struct io_apic *io = owner;
    lib_u32 value;
    lib_memory_copy(&value, lib_uptr_to_pointer(source), bytes);
    if (address & 16u) return write_register(io, value);
    io->select = (lib_u8)value;
    return LIB_STATUS_OK;
}

/* IMCR index 70h disconnects the PIC output without acknowledging it. */
static lib_status imcr_read(void *owner, lib_u16 port, lib_u64 tick, lib_u32 *value)
{
    const struct io_apic *io = owner;
    (void)tick;
    *value = port == 0x23u && io->index == 0x70u ? io->isolated : 0xffu;
    return LIB_STATUS_OK;
}

static lib_status imcr_write(void *owner, lib_u16 port, lib_u8 bytes, lib_u32 value)
{
    struct io_apic *io = owner;
    if (bytes != 1u) return LIB_STATUS_UNSUPPORTED;
    if (port == 0x22u) io->index = (lib_u8)value;
    else if (io->index == 0x70u) io->isolated = (value & 1u) != 0u;
    return LIB_STATUS_OK;
}

lib_bool x86_nxvm_io_apic_isolated(const struct io_apic *io)
{
    return io->isolated;
}

lib_status x86_nxvm_io_apic_create(struct io_apic **out, x86_core_machine *machine)
{
    struct io_apic *io = lib_allocate_zero(1u, sizeof(*io));
    if (!io) return LIB_STATUS_NO_MEMORY;
    *out = io;
    x86_nxvm_io_apic_reset(io);
    const x86_core_machine_interrupt_source source = {io, take, eoi};
    const x86_core_machine_port_route ports[] = {
        {0x22u, imcr_read, imcr_write, io, LIB_FALSE, 0u},
        {0x23u, imcr_read, imcr_write, io, LIB_FALSE, 0u}
    };
    const x86_core_machine_memory_device_route route = {
        .physical_start = 0xfec00000u, .bytes = 4096u,
        .callbacks = {read_mmio, write_mmio, query},
        .mode = X86_CORE_MACHINE_MEMORY_PROVIDER_OVERLAY
    };
    lib_status status = x86_core_machine_bind_interrupt_source(machine, &source);
    if (status == LIB_STATUS_OK)
        status = x86_core_machine_install_port_routes(machine, ports, 2u);
    if (status != LIB_STATUS_OK) return status;
    return x86_core_machine_install_memory_device_routes(machine, &route, 1u,
        LIB_NULL, LIB_NULL, io);
}
