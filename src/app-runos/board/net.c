#include "net_interface.h"
#include "peer.h"
#include "power_interface.h"
#include "resources_interface.h"
#include "lib/types/memory_interface.h"
#include "x86-core-base/machine/yield_interface.h"

/* Intel 82557 C-step SCB. Both BARs address the same register file.
 * Only consume guest descriptors after the executor yields. */
static lib_u32 app_runos_board_csr(const app_runos_board_net *net, lib_u8 offset)
{
    lib_u32 value;
    lib_memory_copy(&value, net->regs + offset, 4);
    return value;
}

static void app_runos_board_interrupt(app_runos_board_net *net)
{
    if (net->regs[1] && !(net->regs[3] & 1u))
        ibmpc_hardware_board_base_pic_irq_source_assert(net->pci.interrupt);
    else ibmpc_hardware_board_base_pic_irq_source_deassert(net->pci.interrupt);
}

static void app_runos_board_phy_reset(app_runos_board_net *net)
{
    static const lib_u16 phy[32] = {
        0x3100, 0x782d, 0x02a8, 0x0154, 0x01e1, 0x41e1, 1, [16] = 3
    };
    lib_memory_copy(net->intel.phy, phy, sizeof(phy));
}

void app_runos_board_net_reset(app_runos_board_net *net)
{
    net->pending = 0;
    net->backlog.count = 0;
    lib_memory_set(net->regs, 0, sizeof(net->regs));
    const lib_u8 index = net->intel.index;
    lib_memory_set(&net->intel, 0, sizeof(net->intel));
    net->intel.index = index;
    lib_u16 *rom = net->intel.rom;
    rom[0] = 0x5202;
    rom[1] = 0x4e55;
    rom[2] = (lib_u16)(0x534fu + index * 256u);
    rom[5] = 0x0101;
    rom[6] = 0x0401;
    rom[10] = 0x4000;
    rom[11] = (lib_u16)(net->pci.subsystem >> 16);
    rom[12] = (lib_u16)net->pci.subsystem;
    rom[63] = 0xbaba;
    for (lib_u8 i = 0; i < 63; ++i) rom[63] -= rom[i];
    lib_memory_copy(net->intel.mac, rom, 6);
    net->regs[15] = 8;
    net->regs[19] = 0x10;
    app_runos_board_phy_reset(net);
    app_runos_board_interrupt(net);
}

/* 93C46 read cycle. The dummy zero following the address lets the
 * driver discover the six address bits before clocking out the word. */
static void app_runos_board_eeprom(app_runos_board_net *net, lib_u8 data)
{
    const lib_u8 old = net->regs[14];
    lib_u8 output = old & 8u;
    if (!(data & 2u)) {
        net->intel.bits = 0;
        net->intel.serial = 0;
        output = 8;
    } else if ((data & 1u) && !(old & 1u)) {
        if (net->intel.bits < 9) {
            net->intel.serial = (lib_u16)((net->intel.serial << 1) | ((data >> 2) & 1u));
            if (net->intel.serial) ++net->intel.bits;
            output = 8;
            if (net->intel.bits == 9) {
                const lib_u16 command = net->intel.serial;
                net->intel.serial = command >> 6 == 6 ? net->intel.rom[command & 63u] : 0xffffu;
                output = 0;
            }
        } else {
            output = (net->intel.serial >> 12) & 8u;
            net->intel.serial <<= 1;
        }
    }
    net->regs[14] = (data & 7u) | output;
}

static void app_runos_board_mdi(app_runos_board_net *net)
{
    lib_u32 value = app_runos_board_csr(net, 16);
    const lib_u8 index = (value >> 16) & 31u;
    if (((value >> 21) & 31u) != 1u) value |= 65535u;
    else if (value & (1u << 27))
        value = (value & 0xffff0000u) | net->intel.phy[index];
    else if (index == 0 && (value & 0x8000u)) app_runos_board_phy_reset(net);
    else if (index == 0 || index == 4 || index >= 16)
        net->intel.phy[index] = (lib_u16)(index ? value : value & ~0x200u);
    value |= 1u << 28;
    lib_memory_copy(net->regs + 16, &value, 4);
    if (value & (1u << 29)) {
        net->regs[1] |= 8u;
        app_runos_board_interrupt(net);
    }
}

static lib_bool app_runos_board_fetch(app_runos_board_net *net, lib_u32 address,
    void *buffer, lib_size bytes)
{
    return app_runos_board_pci_transfer(net->bus, &net->pci, address, buffer,
        bytes, X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ) == LIB_STATUS_OK;
}

static lib_bool app_runos_board_put(app_runos_board_net *net, lib_u32 address,
    void *buffer, lib_size bytes)
{
    return app_runos_board_pci_transfer(net->bus, &net->pci, address, buffer,
        bytes, X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE) == LIB_STATUS_OK;
}

static void app_runos_board_ru_state(app_runos_board_net *net, lib_u8 state)
{
    net->regs[0] = (net->regs[0] & 0xc0u) | state;
    if (state != 16) net->regs[1] |= 0x10u;
}

static lib_bool app_runos_board_deliver(app_runos_board_net *net, lib_u8 *packet, lib_u32 length)
{
    lib_u32 rfd[4];
    const lib_u32 address = net->intel.rx_base + net->intel.ru;
    if (address > LIB_UINT32_MAX - 16u ||
        !app_runos_board_fetch(net, address, rfd, sizeof(rfd)) || (rfd[0] & 0x8000u)) return LIB_FALSE;
    const lib_u32 flags = rfd[0] >> 16;
    const lib_u16 count = (lib_u16)(length | 0xc000u);
    if (flags & 8u) {
        lib_u32 rbd[4];
        const lib_u32 buffer = rfd[2];
        if (!app_runos_board_fetch(net, buffer, rbd, sizeof(rbd)) ||
            length > (rbd[3] & 0x3fffu) || (rbd[0] & 0x4000u) ||
            !app_runos_board_put(net, rbd[2], packet, length)) return LIB_FALSE;
        rbd[0] = count;
        if (!app_runos_board_put(net, buffer, rbd, 2)) return LIB_FALSE;
    } else {
        if (length > (rfd[3] >> 16 & 0x3fffu) ||
            !app_runos_board_put(net, address + 16u, packet, length)) return LIB_FALSE;
        rfd[3] = count;
        if (!app_runos_board_put(net, address + 12u, &rfd[3], 2)) return LIB_FALSE;
    }
    rfd[0] = 0xa000u | ((packet[0] & 1u) ? 2u : 0u);
    if (!app_runos_board_put(net, address, rfd, 2)) return LIB_FALSE;
    ++net->intel.counters[9];
    net->intel.ru = rfd[1];
    net->regs[1] |= 0x40u;
    if (flags & 0xc000u) app_runos_board_ru_state(net, flags & 0x8000u ? 8 : 4);
    return LIB_TRUE;
}

static lib_bool app_runos_board_accept_frame(const app_runos_board_net *net, const lib_u8 *frame)
{
    static const lib_u8 broadcast[6] = {255,255,255,255,255,255};
    if (net->intel.config[15] & 1u) return LIB_TRUE;
    if (!(frame[0] & 1u)) return !lib_memory_compare(frame, net->intel.mac, 6);
    if (!lib_memory_compare(frame, broadcast, 6)) return !(net->intel.config[15] & 2u);
    if (net->intel.config[21] & 8u) return LIB_TRUE;
    for (unsigned i = 0; i < net->intel.multicast_bytes / 6u; ++i)
        if (!lib_memory_compare(frame, net->intel.multicast[i], 6)) return LIB_TRUE;
    return LIB_FALSE;
}

static void app_runos_board_receive(app_runos_board_net *net, lib_u8 *frame, lib_u32 size)
{
    if (!app_runos_board_deliver(net, frame, size)) {
        ++net->intel.counters[12];
        app_runos_board_ru_state(net, 8);
    }
}

void app_runos_board_receive_frame(void *owner, const lib_u8 *packet, lib_u32 size)
{
    app_runos_board_net *net = owner;
    lib_u8 frame[1518];
    if (size < 14 || size > sizeof(frame) || !app_runos_board_accept_frame(net, packet)) return;
    const lib_u8 state = net->regs[0] & 0x3cu;
    if (state == 16) {
        lib_memory_copy(frame, packet, size);
        app_runos_board_receive(net, frame, size);
        app_runos_board_interrupt(net);
    } else if (state == 8 && net->backlog.count < APP_RUNOS_BOARD_RX_SLOTS) {
        const unsigned slot = (net->backlog.head + net->backlog.count++) % APP_RUNOS_BOARD_RX_SLOTS;
        lib_memory_copy(net->backlog.frames[slot], packet, size);
        net->backlog.bytes[slot] = (lib_u16)size;
    }
}

/* Keep RNR visible until the guest issues Start or Resume. Neither
 * queued arrivals nor link overflow authorize descriptor access. */
static void app_runos_board_resume_receive(app_runos_board_net *net)
{
    app_runos_board_ru_state(net, 16);
    while (net->backlog.count && (net->regs[0] & 0x3cu) == 16) {
        const unsigned slot = net->backlog.head;
        app_runos_board_receive(net, net->backlog.frames[slot], net->backlog.bytes[slot]);
        net->backlog.head = (slot + 1u) % APP_RUNOS_BOARD_RX_SLOTS;
        --net->backlog.count;
    }
}

static lib_bool app_runos_board_send(app_runos_board_net *net, lib_u32 address, lib_u32 command)
{
    lib_u32 tx[2];
    lib_u8 packet[1518];
    if (!app_runos_board_fetch(net, address + 8u, tx, sizeof(tx))) return LIB_FALSE;
    lib_u32 length = tx[1] & 0x3fffu;
    if (length > sizeof(packet) || (length &&
        !app_runos_board_fetch(net, address + 16u, packet, length))) return LIB_FALSE;
    if (command & 8u) {
        lib_u32 pointer = tx[0];
        for (lib_u32 i = 0; i < (tx[1] >> 24); ++i) {
            lib_u32 tbd[2];
            if (!app_runos_board_fetch(net, pointer, tbd, sizeof(tbd))) return LIB_FALSE;
            const lib_u32 size = tbd[1] & 0x3fffu;
            if (size > sizeof(packet) - length || (size &&
                !app_runos_board_fetch(net, tbd[0], packet + length, size))) return LIB_FALSE;
            length += size;
            if (tbd[1] & 0x10000u) break;
            pointer += 8u;
        }
    }
    if (length < 14) return LIB_FALSE;
    ++net->intel.counters[0];
    if (net->link.send && !(net->intel.config[10] & 0xc0u)) {
        net->link.send(net->link.context, packet, length);
        return LIB_TRUE;
    }
    const lib_u32 reply = net->intel.config[10] & 0xc0u ? length :
        (lib_u32)app_runos_board_peer(packet, length);
    if (reply) app_runos_board_receive_frame(net, packet, reply);
    return LIB_TRUE;
}

static lib_bool app_runos_board_execute(app_runos_board_net *net, lib_u32 address, lib_u32 command)
{
    switch (command & 7u) {
    case 0: return LIB_TRUE;
    case 1: return app_runos_board_fetch(net, address + 8u, net->intel.mac, 6);
    case 2: return app_runos_board_fetch(net, address + 8u, net->intel.config, 22);
    case 3: {
        lib_u16 bytes;
        if (!app_runos_board_fetch(net, address + 8u, &bytes, 2) ||
            bytes > sizeof(net->intel.multicast) || bytes % 6u) return LIB_FALSE;
        if (bytes && !app_runos_board_fetch(net, address + 10u, net->intel.multicast, bytes)) return LIB_FALSE;
        net->intel.multicast_bytes = bytes;
        return LIB_TRUE;
    }
    case 4: return app_runos_board_send(net, address, command);
    case 7: return LIB_TRUE;
    default: return LIB_FALSE;
    }
}

/* Suspended chains may be extended by clearing S on the last block.
 * Never execute that block again on resume. */
static void app_runos_board_commands(app_runos_board_net *net)
{
    unsigned i;
    for (i = 0; i < 64; ++i) {
        const lib_u32 address = net->intel.tx_base + net->intel.cu;
        lib_u32 block[2];
        if (address > LIB_UINT32_MAX - 16u ||
            !app_runos_board_fetch(net, address, block, sizeof(block))) break;
        const lib_u32 command = block[0] >> 16;
        const lib_bool ok = app_runos_board_execute(net, address, command);
        block[0] = ok ? 0xa000u : 0x8000u;
        if (!app_runos_board_put(net, address, block, 2)) break;
        if (command & 0x2000u) net->regs[1] |= 0x80u;
        net->intel.cu = block[1];
        if (!(command & 0xc000u)) continue;
        net->regs[0] = (net->regs[0] & 0x3fu) | (command & 0x8000u ? 0 : 0x40u);
        net->regs[1] |= 0x20u;
        return;
    }
    if (i == 64) {
        net->regs[0] = (net->regs[0] & 0x3fu) | 0x80u;
        net->pending = 1;
        return;
    }
    net->regs[0] &= 0x3fu;
    net->regs[1] |= 0x20u;
}

static void app_runos_board_scb(app_runos_board_net *net)
{
    const lib_u32 pointer = app_runos_board_csr(net, 4);
    const lib_u8 action = net->regs[2];
    net->regs[2] = 0;
    switch (action & 7u) {
    case 1: net->intel.ru = pointer; app_runos_board_resume_receive(net); break;
    case 2: app_runos_board_resume_receive(net); break;
    case 4: net->backlog.count = 0; app_runos_board_ru_state(net, 0); break;
    case 6: net->intel.rx_base = pointer; break;
    default: break;
    }
    switch (action >> 4) {
    case 1:
        net->intel.cu = pointer;
        app_runos_board_commands(net);
        break;
    case 2:
        if (net->regs[0] & 0x40u) app_runos_board_commands(net);
        break;
    case 4: net->intel.stats = pointer; break;
    case 5:
    case 7:
        net->intel.counters[16] = action & 32u ? 0xa007u : 0xa005u;
        if (app_runos_board_put(net, net->intel.stats, net->intel.counters, 68) && (action & 32u))
            lib_memory_set(net->intel.counters, 0, 68);
        break;
    case 6: net->intel.tx_base = pointer; break;
    default: break;
    }
}

void app_runos_board_net_service(app_runos_board_net *net)
{
    const lib_u8 pending = net->pending;
    net->pending = 0;
    if (pending == 1) app_runos_board_commands(net);
    else if (pending == 8) {
        const lib_u32 port = app_runos_board_csr(net, 8);
        lib_u32 result[2] = {0xffffffffu, 0};
        app_runos_board_put(net, port & ~15u, result, sizeof(result));
    } else {
        app_runos_board_scb(net);
        if (net->regs[0] & 0x80u) net->pending = 1;
    }
    app_runos_board_interrupt(net);
}

static lib_status app_runos_board_intel_read(void *owner, lib_u16 port, lib_u64 tick, lib_u32 *out)
{
    (void)tick;
    app_runos_board_net *net = owner;
    const lib_u8 offset = port & 63u;
    *out = app_runos_board_csr(net, offset);
    return LIB_STATUS_OK;
}

static lib_status app_runos_board_intel_write(void *owner, lib_u16 port, lib_u8 bytes, lib_u32 value)
{
    app_runos_board_net *net = owner;
    const lib_u8 offset = port & 63u;
    for (lib_u8 i = 0; i < bytes; ++i) {
        const lib_u8 byte = (lib_u8)(value >> (8u * i));
        const lib_u8 reg = offset + i;
        if (reg == 1) net->regs[1] &= (lib_u8)~byte;
        else if (reg == 3) {
            if (byte & 2u) net->regs[1] |= 4u;
            net->regs[3] = byte & 1u;
        } else if (reg == 14) app_runos_board_eeprom(net, byte);
        else if (reg >= 2) net->regs[reg] = byte;
    }
    /* Only SCB status and mask writes affect the line directly.
     * Reset and interrupt-enabled MDI completion publish their own IRQ. */
    if (offset < 4) {
        if (offset <= 2 && offset + bytes > 2 && net->regs[2]) net->pending = 2;
        app_runos_board_interrupt(net);
    } else if (offset + bytes == 12) {
        const lib_u8 operation = net->regs[8] & 15u;
        if (!operation || operation == 2) app_runos_board_net_reset(net);
        if (operation == 1) net->pending = 8;
    } else if (offset + bytes == 20) {
        app_runos_board_mdi(net);
    }
    if (net->pending) x86_core_base_machine_yield_budget(net->bus->core);
    return LIB_STATUS_OK;
}

static lib_status app_runos_board_intel_query(void *owner, lib_u32 address, lib_uptr bytes,
    x86_core_base_machine_memory_access access)
{
    (void)owner;
    (void)access;
    return (bytes == 1 || bytes == 2 || bytes == 4) && !(address & (bytes - 1u)) ?
        LIB_STATUS_OK : LIB_STATUS_UNSUPPORTED;
}

static lib_status app_runos_board_intel_load(void *owner, lib_u32 address, lib_uptr dest,
    lib_uptr bytes, lib_bool observe)
{
    (void)observe;
    lib_u32 value = 0;
    if ((address & 4095u) < 64u) app_runos_board_intel_read(owner, (lib_u16)address, 0, &value);
    lib_memory_copy(lib_uptr_to_pointer(dest), &value, bytes);
    return LIB_STATUS_OK;
}

static lib_status app_runos_board_intel_store(void *owner, lib_u32 address, lib_uptr source, lib_uptr bytes)
{
    if ((address & 4095u) >= 64u) return LIB_STATUS_OK;
    lib_u32 value = 0;
    lib_memory_copy(&value, lib_uptr_to_pointer(source), bytes);
    return app_runos_board_intel_write(owner, (lib_u16)address, (lib_u8)bytes, value);
}

lib_status app_runos_board_net_install(app_runos_board_net *net, app_runos_board_pci_bus *bus, lib_u8 index)
{
    net->intel.index = index;
    net->bus = bus;
    net->pci = (app_runos_board_pci_function){
        .identity = 0x12298086u, .class_revision = 0x02000003u, .subsystem = 0x005c1014u,
        .interrupt = index ? bus->power->second_net_irq : bus->power->net_irq, .wired_irq = APP_RUNOS_BOARD_NET_IRQ,
        .master_capable = LIB_TRUE, .bars = {
            {.bytes = 4096, .owner = net},
            {.bytes = 64, .io = LIB_TRUE, .owner = net,
             .ports = {app_runos_board_intel_read, app_runos_board_intel_write}}
        }
    };
    bus->slots[8 + index] = &net->pci;
    app_runos_board_net_reset(net);
    const x86_core_base_machine_memory_device_route route = {
        .physical_start = APP_RUNOS_BOARD_HIGH_PCI_FIRST, .bytes = 4096,
        .callbacks = {app_runos_board_intel_load, app_runos_board_intel_store, app_runos_board_intel_query},
        .mode = X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_OVERLAY
    };
    lib_status status = x86_core_base_machine_install_memory_device_routes(bus->core,
        &route, 1, LIB_NULL, LIB_NULL, net);
    if (status != LIB_STATUS_OK) return status;
    return x86_core_base_machine_set_memory_device_range(bus->core, net, 0, 0);
}
