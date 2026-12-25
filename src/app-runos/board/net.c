#include "net_interface.h"
#include "peer.h"
#include "resources_interface.h"
#include "x86-core-base/machine/yield_interface.h"
#include "power_interface.h"
#include "lib/types/memory_interface.h"

enum {
    APP_RUNOS_BOARD_TX = 0x10, APP_RUNOS_BOARD_BUFFER = 0x30,
    APP_RUNOS_BOARD_CONTROL = 0x37, APP_RUNOS_BOARD_READ = 0x38,
    APP_RUNOS_BOARD_WRITE = 0x3a, APP_RUNOS_BOARD_MASK = 0x3c,
    APP_RUNOS_BOARD_STATUS = 0x3e, APP_RUNOS_BOARD_RECEIVE = 0x44
};

static lib_u32 app_runos_board_reg(const app_runos_board_net *net, lib_u8 offset, lib_size size)
{
    lib_u32 value = 0;
    lib_memory_copy(&value, net->regs + offset, size);
    return value;
}

static void app_runos_board_net_irq(app_runos_board_net *net)
{
    if (app_runos_board_reg(net, APP_RUNOS_BOARD_MASK, 2) & app_runos_board_reg(net, APP_RUNOS_BOARD_STATUS, 2))
        nxvm_hardware_board_base_pic_irq_source_assert(net->pci.interrupt);
    else nxvm_hardware_board_base_pic_irq_source_deassert(net->pci.interrupt);
}

void app_runos_board_net_reset(app_runos_board_net *net)
{
    static const lib_u8 defaults[256] = {
        2,0x52,0x55,0x4e,0x4f,0x53,
        [0x11] = 0x20, [0x15] = 0x20, [0x19] = 0x20, [0x1d] = 0x20,
        [0x37] = 1, [0x38] = 0xf0, [0x39] = 0xff,
        [0x43] = 0x74, [0x51] = 0x0c, [0x52] = 0x40, [0x58] = 0xc0,
        /* 100BASE-TX full duplex, link up and negotiation completed. */
        [0x63] = 0x31, [0x64] = 0x2d, [0x65] = 0x78, [0x66] = 0xe1, [0x67] = 1,
        [0x68] = 0xe1, [0x69] = 0x41, [0x6a] = 1
    };
    net->pending = 0;
    lib_memory_copy(net->regs, defaults, sizeof(defaults));
    app_runos_board_net_irq(net);
}

static lib_u32 app_runos_board_fcs(const lib_u8 *data, lib_size bytes)
{
    lib_u32 crc = LIB_UINT32_MAX;
    for (lib_size i = 0; i < bytes; ++i) {
        crc ^= data[i];
        for (lib_u8 j = 0; j < 8; ++j)
            crc = (crc >> 1) ^ ((crc & 1u) ? 0xedb88320u : 0u);
    }
    return ~crc;
}

static lib_u32 app_runos_board_ring_mask(const app_runos_board_net *net)
{
    return (8192u << ((net->regs[APP_RUNOS_BOARD_RECEIVE + 1] >> 3) & 3u)) - 1u;
}

static lib_u32 app_runos_board_available_rx(const app_runos_board_net *net)
{
    return (app_runos_board_reg(net, APP_RUNOS_BOARD_WRITE, 2) -
        app_runos_board_reg(net, APP_RUNOS_BOARD_READ, 2) - 16u) & app_runos_board_ring_mask(net);
}

static void app_runos_board_receive(app_runos_board_net *net, lib_u8 *packet, lib_u32 length)
{
    const lib_u32 base = app_runos_board_reg(net, APP_RUNOS_BOARD_BUFFER, 4);
    const lib_u32 mask = app_runos_board_ring_mask(net);
    const lib_u32 head = app_runos_board_reg(net, APP_RUNOS_BOARD_WRITE, 2) & mask;
    const lib_u32 span = (length + 11u) & ~3u;
    if (!(net->regs[APP_RUNOS_BOARD_CONTROL] & 8u)) return;
    if (span + app_runos_board_available_rx(net) > mask) {
        net->regs[APP_RUNOS_BOARD_STATUS] |= 0x10u;
        return;
    }
    const lib_u32 header = ((length + 4u) << 16) | ((packet[4] & 1u) ? 0x2001u : 0x4001u);
    const lib_u32 crc = app_runos_board_fcs(packet + 4, length);
    lib_memory_copy(packet, &header, 4);
    lib_memory_copy(packet + 4 + length, &crc, 4);
    const lib_u32 bytes = length + 8u;
    lib_u32 first = bytes;
    if (head + bytes > mask + 1u && (!(net->regs[APP_RUNOS_BOARD_RECEIVE] & 0x80u) || mask == 65535u))
        first = mask + 1u - head;
    if (base > LIB_UINT32_MAX - head ||
        app_runos_board_pci_transfer(net->bus, &net->pci, base + head, packet, first,
            X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE) != LIB_STATUS_OK ||
        (bytes > first && app_runos_board_pci_transfer(net->bus, &net->pci, base, packet + first,
            bytes - first, X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE) != LIB_STATUS_OK)) {
        net->regs[APP_RUNOS_BOARD_STATUS] |= 2u;
        return;
    }
    const lib_u32 next = (head + span) & mask;
    lib_memory_copy(net->regs + APP_RUNOS_BOARD_WRITE, &next, 2);
    net->regs[APP_RUNOS_BOARD_STATUS] |= 1u;
}

static void app_runos_board_transmit(app_runos_board_net *net, lib_u8 reg, lib_u32 value)
{
    lib_u8 packet[4 + 1518 + 4];
    const lib_u32 length = value & 0x1fffu;
    const lib_u32 base = app_runos_board_reg(net, reg + 16u, 4);
    if (!(net->regs[APP_RUNOS_BOARD_CONTROL] & 4u)) return;
    lib_u32 status = (value & 0x3f1fffu) | 0x2000u;
    if (length > 1518u || app_runos_board_pci_transfer(net->bus, &net->pci, base, packet + 4,
        length, X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ) != LIB_STATUS_OK) {
        status |= 0x40000000u;
        net->regs[APP_RUNOS_BOARD_STATUS] |= 8u;
    } else {
        status |= 0x8000u;
        net->regs[APP_RUNOS_BOARD_STATUS] |= 4u;
        const lib_u32 reply = (app_runos_board_reg(net, 0x40, 4) & 0x60000u) == 0x60000u ?
            length : (lib_u32)app_runos_board_peer(packet + 4, length);
        if (reply >= 14) app_runos_board_receive(net, packet, reply);
    }
    lib_memory_copy(net->regs + reg, &status, 4);
}

/* The Machine services the descriptor after the issuing transfer and
 * before re-entry. Only that boundary may access DMA memory. */
void app_runos_board_net_service(app_runos_board_net *net)
{
    const lib_u8 reg = net->pending;
    net->pending = 0;
    app_runos_board_transmit(net, reg, app_runos_board_reg(net, reg, 4));
    app_runos_board_net_irq(net);
}

/* TSAD groups ownership, abort, underrun and completion by descriptor. */
static lib_u16 app_runos_board_tx_summary(const app_runos_board_net *net)
{
    lib_u16 summary = 0;
    for (lib_u8 i = 0; i < 4; ++i) {
        const lib_u32 status = app_runos_board_reg(net, APP_RUNOS_BOARD_TX + 4u * i, 4);
        const lib_u32 flags = ((status >> 13) & 1u) | ((status >> 26) & 0x10u) |
            ((status >> 6) & 0x100u) | ((status >> 3) & 0x1000u);
        summary |= (lib_u16)(flags << i);
    }
    return summary;
}

static lib_status app_runos_board_net_read(void *owner, lib_u16 port, lib_u64 tick, lib_u32 *out)
{
    (void)tick;
    app_runos_board_net *net = owner;
    const lib_u8 reg = (lib_u8)port;
    if (reg == 0x60u) {
        *out = app_runos_board_tx_summary(net);
    } else if (reg == APP_RUNOS_BOARD_CONTROL) {
        *out = (net->regs[reg] & 12u) | (app_runos_board_available_rx(net) == 0);
    } else {
        *out = app_runos_board_reg(net, reg, reg > 252u ? 256u - reg : 4u);
    }
    return LIB_STATUS_OK;
}

static lib_status app_runos_board_net_write(void *owner, lib_u16 port, lib_u8 bytes, lib_u32 value)
{
    app_runos_board_net *net = owner;
    const lib_u8 reg = (lib_u8)port;
    if (reg == APP_RUNOS_BOARD_CONTROL && (value & 16u)) {
        app_runos_board_net_reset(net);
        return LIB_STATUS_OK;
    }
    if (reg >= APP_RUNOS_BOARD_TX && reg < 0x20 && bytes == 4 && !(reg & 3u)) {
        lib_memory_copy(net->regs + reg, &value, 4);
        net->pending = reg;
        x86_core_base_machine_yield_budget(net->bus->core);
    } else if (reg == APP_RUNOS_BOARD_STATUS) {
        const lib_u32 pending = app_runos_board_reg(net, reg, 2) & ~value;
        lib_memory_copy(net->regs + reg, &pending, 2);
    } else if (reg != APP_RUNOS_BOARD_WRITE && reg != 0x58u && reg != 0x64u && reg != 0x68u && reg != 0x6au) {
        if (reg == 0x40u) value = (value & 0x007fffffu) | 0x74000000u;
        /* Auto-load is synchronous. The normal bank is visible on return. */
        if (reg == 0x50u) value = (value & 0xc0u) == 0x40u ? 0u : value & 0xc0u;
        if (reg == 0x62u) value &= ~0x8200u;
        lib_memory_copy(net->regs + reg, &value, bytes);
    }
    app_runos_board_net_irq(net);
    return LIB_STATUS_OK;
}

static lib_status app_runos_board_net_query(void *owner, lib_u32 address, lib_uptr bytes,
    x86_core_base_machine_memory_access access)
{
    (void)owner;
    (void)access;
    return (bytes == 1 || bytes == 2 || bytes == 4) && !(address & (bytes - 1u)) ?
        LIB_STATUS_OK : LIB_STATUS_UNSUPPORTED;
}

static lib_status app_runos_board_net_load(void *owner, lib_u32 address, lib_uptr dest, lib_uptr bytes, lib_bool observe)
{
    (void)observe;
    lib_u32 value;
    const lib_status status = app_runos_board_net_read(owner, (lib_u8)address, 0, &value);
    lib_memory_copy(lib_uptr_to_pointer(dest), &value, bytes);
    return status;
}

static lib_status app_runos_board_net_store(void *owner, lib_u32 address, lib_uptr source, lib_uptr bytes)
{
    lib_u32 value = 0;
    lib_memory_copy(&value, lib_uptr_to_pointer(source), bytes);
    return app_runos_board_net_write(owner, (lib_u8)address, (lib_u8)bytes, value);
}

lib_status app_runos_board_net_install(app_runos_board_net *net, app_runos_board_pci_bus *bus)
{
    net->bus = bus;
    net->pci = (app_runos_board_pci_function){
        .identity = 0x813910ecu, .class_revision = 0x02000010u,
        .interrupt = bus->power->net_irq, .wired_irq = APP_RUNOS_BOARD_NET_IRQ,
        .master_capable = LIB_TRUE, .bars = {{
            .bytes = 256, .io = LIB_TRUE, .owner = net,
            .ports = {app_runos_board_net_read, app_runos_board_net_write}
        }, {.bytes = 256, .owner = net}}
    };
    bus->slots[8] = &net->pci;
    app_runos_board_net_reset(net);
    const x86_core_base_machine_memory_device_route route = {
        .physical_start = APP_RUNOS_BOARD_PCI_FIRST, .bytes = 256,
        .callbacks = {app_runos_board_net_load, app_runos_board_net_store, app_runos_board_net_query},
        .mode = X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_OVERLAY
    };
    lib_status status = x86_core_base_machine_install_memory_device_routes(bus->core,
        &route, 1, LIB_NULL, LIB_NULL, net);
    if (status != LIB_STATUS_OK) return status;
    return x86_core_base_machine_set_memory_device_range(bus->core, net, 0, 0);
}
