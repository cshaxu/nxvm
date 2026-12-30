#include "lib/types/memory_interface.h"
#include "ibmpc-hardware/board-base/io_apic.h"
#include "x86-core-base/machine/interrupt_interface.h"

#define IBMPC_HARDWARE_BOARD_BASE_IOAPIC_PINS 24u
#define IBMPC_HARDWARE_BOARD_BASE_IOAPIC_MASK 0x10000u
#define IBMPC_HARDWARE_BOARD_BASE_IOAPIC_LEVEL 0x8000u
#define IBMPC_HARDWARE_BOARD_BASE_IOAPIC_REMOTE 0x4000u

typedef struct ibmpc_hardware_board_base_redirection {
    lib_u32 low;
    lib_u32 high;
    lib_u8 in_service;
} ibmpc_hardware_board_base_redirection;

struct ibmpc_hardware_board_base_io_apic {
    ibmpc_hardware_board_base_redirection pin[IBMPC_HARDWARE_BOARD_BASE_IOAPIC_PINS];
    lib_u32 asserted;
    lib_u32 pending;
    lib_u32 id;
    lib_u8 select;
    lib_u8 index;
    lib_bool isolated;
};

void ibmpc_hardware_board_base_io_apic_reset(struct ibmpc_hardware_board_base_io_apic *io)
{
    const lib_u32 levels = io->asserted;
    *io = (struct ibmpc_hardware_board_base_io_apic){.id = 1u << 24, .asserted = levels};
    for (lib_size i = 0; i < IBMPC_HARDWARE_BOARD_BASE_IOAPIC_PINS; ++i) io->pin[i].low = IBMPC_HARDWARE_BOARD_BASE_IOAPIC_MASK;
}

/* Board input is the resolved logical assertion, independent of wire
 * polarity. ISA timer goes to INTIN2. No device owns cascade IRQ2. */
void ibmpc_hardware_board_base_io_apic_line(struct ibmpc_hardware_board_base_io_apic *io, lib_u8 irq, lib_bool high)
{
    const lib_u8 pin = irq == 0u ? 2u : irq;
    const lib_u32 bit = 1u << pin;
    const ibmpc_hardware_board_base_redirection *route = &io->pin[pin];
    if (high) {
        io->asserted |= bit;
        if (!(route->low & IBMPC_HARDWARE_BOARD_BASE_IOAPIC_MASK) && !route->in_service) io->pending |= bit;
    } else {
        io->asserted &= ~bit;
        if (route->low & IBMPC_HARDWARE_BOARD_BASE_IOAPIC_LEVEL) io->pending &= ~bit;
    }
}

static void ibmpc_hardware_board_base_refresh_level(struct ibmpc_hardware_board_base_io_apic *io, lib_u32 pin)
{
    const ibmpc_hardware_board_base_redirection *route = &io->pin[pin];
    const lib_u32 bit = 1u << pin;
    if ((route->low & (IBMPC_HARDWARE_BOARD_BASE_IOAPIC_LEVEL | IBMPC_HARDWARE_BOARD_BASE_IOAPIC_MASK)) == IBMPC_HARDWARE_BOARD_BASE_IOAPIC_LEVEL &&
            !route->in_service && (io->asserted & bit))
        io->pending |= bit;
}

static lib_bool ibmpc_hardware_board_base_take(void *owner, x86_core_base_machine_interrupt_message *message)
{
    struct ibmpc_hardware_board_base_io_apic *io = owner;
    if (!io->pending) return LIB_FALSE;
    for (lib_u32 pin = 0; pin < IBMPC_HARDWARE_BOARD_BASE_IOAPIC_PINS; ++pin) {
        const lib_u32 bit = 1u << pin;
        if (!(io->pending & bit)) continue;
        ibmpc_hardware_board_base_redirection *route = &io->pin[pin];
        io->pending &= ~bit;
        *message = (x86_core_base_machine_interrupt_message){
            .vector = (lib_u8)route->low, .destination = (lib_u8)(route->high >> 24),
            .logical = (route->low & 0x800u) != 0u,
            .lowest_priority = (route->low & 0x100u) != 0u,
            .level = (route->low & IBMPC_HARDWARE_BOARD_BASE_IOAPIC_LEVEL) != 0u
        };
        if (message->level) route->in_service = message->vector;
        return LIB_TRUE;
    }
    return LIB_FALSE;
}

static void ibmpc_hardware_board_base_eoi(void *owner, lib_u8 vector)
{
    struct ibmpc_hardware_board_base_io_apic *io = owner;
    for (lib_u32 pin = 0; pin < IBMPC_HARDWARE_BOARD_BASE_IOAPIC_PINS; ++pin) {
        if (io->pin[pin].in_service != vector) continue;
        io->pin[pin].in_service = 0u;
        ibmpc_hardware_board_base_refresh_level(io, pin);
    }
}

static lib_u32 ibmpc_hardware_board_base_read_register(const struct ibmpc_hardware_board_base_io_apic *io)
{
    if (io->select == 1u) return ((IBMPC_HARDWARE_BOARD_BASE_IOAPIC_PINS - 1u) << 16) | 0x11u;
    if (io->select == 0u || io->select == 2u) return io->id;
    const lib_u32 pin = (io->select - 0x10u) / 2u;
    if (pin >= IBMPC_HARDWARE_BOARD_BASE_IOAPIC_PINS) return 0u;
    const ibmpc_hardware_board_base_redirection *route = &io->pin[pin];
    if (io->select & 1u) return route->high;
    return route->low | (route->in_service ? IBMPC_HARDWARE_BOARD_BASE_IOAPIC_REMOTE : 0u);
}

/* Fixed and lowest priority only. The local controller resolves destinations. */
static lib_status ibmpc_hardware_board_base_write_register(struct ibmpc_hardware_board_base_io_apic *io, lib_u32 value)
{
    if (io->select == 0u) io->id = value & 0x0f000000u;
    const lib_u32 pin = (io->select - 0x10u) / 2u;
    if (pin >= IBMPC_HARDWARE_BOARD_BASE_IOAPIC_PINS) return LIB_STATUS_OK;
    ibmpc_hardware_board_base_redirection *route = &io->pin[pin];
    const lib_bool upper = (io->select & 1u) != 0u;
    const lib_u32 high = upper ? value & 0xff000000u : route->high;
    const lib_u32 low = upper ? route->low : value & 0x1afffu;
    if (!(low & IBMPC_HARDWARE_BOARD_BASE_IOAPIC_MASK)) {
        if ((low & 0x700u) > 0x100u || (low & 0xffu) < 16u)
            return LIB_STATUS_UNSUPPORTED;
    }
    if ((low & IBMPC_HARDWARE_BOARD_BASE_IOAPIC_MASK) || ((low ^ route->low) & IBMPC_HARDWARE_BOARD_BASE_IOAPIC_LEVEL))
        io->pending &= ~(1u << pin);
    route->low = low;
    route->high = high;
    ibmpc_hardware_board_base_refresh_level(io, pin);
    return LIB_STATUS_OK;
}

static lib_status ibmpc_hardware_board_base_query(void *owner, lib_u32 address, lib_uptr bytes,
    x86_core_base_machine_memory_access access)
{
    (void)owner;
    (void)access;
    const lib_u32 offset = address & 4095u;
    return bytes == 4u && (offset == 0u || offset == 16u) ?
        LIB_STATUS_OK : LIB_STATUS_UNSUPPORTED;
}

static lib_status ibmpc_hardware_board_base_read_mmio(void *owner, lib_u32 address, lib_uptr dest,
    lib_uptr bytes, lib_bool observe)
{
    (void)observe;
    const struct ibmpc_hardware_board_base_io_apic *io = owner;
    const lib_u32 value = (address & 16u) ? ibmpc_hardware_board_base_read_register(io) : io->select;
    lib_memory_copy(lib_uptr_to_pointer(dest), &value, bytes);
    return LIB_STATUS_OK;
}

static lib_status ibmpc_hardware_board_base_write_mmio(void *owner, lib_u32 address, lib_uptr source, lib_uptr bytes)
{
    struct ibmpc_hardware_board_base_io_apic *io = owner;
    lib_u32 value;
    lib_memory_copy(&value, lib_uptr_to_pointer(source), bytes);
    if (address & 16u) return ibmpc_hardware_board_base_write_register(io, value);
    io->select = (lib_u8)value;
    return LIB_STATUS_OK;
}

/* IMCR index 70h disconnects the PIC output without acknowledging it. */
static lib_status ibmpc_hardware_board_base_imcr_read(void *owner, lib_u16 port, lib_u64 tick, lib_u32 *value)
{
    const struct ibmpc_hardware_board_base_io_apic *io = owner;
    (void)tick;
    *value = port == 0x23u && io->index == 0x70u ? io->isolated : 0xffu;
    return LIB_STATUS_OK;
}

static lib_status ibmpc_hardware_board_base_imcr_write(void *owner, lib_u16 port, lib_u8 bytes, lib_u32 value)
{
    struct ibmpc_hardware_board_base_io_apic *io = owner;
    if (bytes != 1u) return LIB_STATUS_UNSUPPORTED;
    if (port == 0x22u) io->index = (lib_u8)value;
    else if (io->index == 0x70u) io->isolated = (value & 1u) != 0u;
    return LIB_STATUS_OK;
}

lib_bool ibmpc_hardware_board_base_io_apic_isolated(const struct ibmpc_hardware_board_base_io_apic *io)
{
    return io->isolated;
}

lib_status ibmpc_hardware_board_base_io_apic_create(struct ibmpc_hardware_board_base_io_apic **out, x86_core_base_machine_context *machine)
{
    struct ibmpc_hardware_board_base_io_apic *io = lib_allocate_zero(1u, sizeof(*io));
    if (!io) return LIB_STATUS_NO_MEMORY;
    *out = io;
    ibmpc_hardware_board_base_io_apic_reset(io);
    const x86_core_base_machine_interrupt_source source = {io, ibmpc_hardware_board_base_take, ibmpc_hardware_board_base_eoi};
    const x86_core_base_machine_port_route ports[] = {
        {0x22u, ibmpc_hardware_board_base_imcr_read, ibmpc_hardware_board_base_imcr_write, io, LIB_FALSE, 0u},
        {0x23u, ibmpc_hardware_board_base_imcr_read, ibmpc_hardware_board_base_imcr_write, io, LIB_FALSE, 0u}
    };
    const x86_core_base_machine_memory_device_route route = {
        .physical_start = 0xfec00000u, .bytes = 4096u,
        .callbacks = {ibmpc_hardware_board_base_read_mmio, ibmpc_hardware_board_base_write_mmio, ibmpc_hardware_board_base_query},
        .mode = X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_OVERLAY
    };
    lib_status status = x86_core_base_machine_bind_interrupt_source(machine, &source);
    if (status == LIB_STATUS_OK)
        status = x86_core_base_machine_install_port_routes(machine, ports, 2u);
    if (status != LIB_STATUS_OK) return status;
    return x86_core_base_machine_install_memory_device_routes(machine, &route, 1u,
        LIB_NULL, LIB_NULL, io);
}
