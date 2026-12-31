#include "pci_interface.h"
#include "power_interface.h"
#include "resources_interface.h"

#define APP_RUNOS_BOARD_PCI_ADDRESS 0xcf8u
#define APP_RUNOS_BOARD_PCI_DATA 0xcfcu
#define APP_RUNOS_BOARD_PCI_ENABLE 0x80000000u

lib_status app_runos_board_pci_reset(app_runos_board_pci_bus *bus)
{
    bus->address = 0u;
    if (bus->power) bus->power->decode = LIB_FALSE;
    for (app_runos_board_pci_bar *bar = bus->resources; bar; bar = bar->next) {
        const lib_status status = app_runos_board_pci_move(bus, bar, 0u, 0u);
        if (status != LIB_STATUS_OK) return status;
    }
    for (lib_u32 index = 0; index < 32u; ++index) {
        app_runos_board_pci_function *device = bus->slots[index];
        if (!device) continue;
        device->cache_line = 0u;
        /* Fixed primary compatibility channel, Interrupt Line is metadata. */
        device->command = index == 1u ? 1u : 0u;
        device->line = device->wired_irq;
        if (device->interrupt) ibmpc_hardware_board_base_pic_irq_source_deassert(device->interrupt);
    }
    return LIB_STATUS_OK;
}

static app_runos_board_pci_function *app_runos_board_selected(const app_runos_board_pci_bus *bus)
{
    if ((bus->address & 0x80ff0700u) != APP_RUNOS_BOARD_PCI_ENABLE) return LIB_NULL;
    return bus->slots[(bus->address >> 11u) & 31u];
}

static lib_u32 app_runos_board_configuration(const app_runos_board_pci_bus *bus, lib_u32 offset)
{
    const app_runos_board_pci_function *device = app_runos_board_selected(bus);
    if (!device) return LIB_UINT32_MAX;
    if (offset >= 0x10u && offset < 0x28u) {
        const app_runos_board_pci_bar *bar = &device->bars[(offset - 0x10u) / 4u];
        return bar->base | (bar->io ? 1u : bar->prefetch ? 8u : 0u);
    }
    /* PIIX4 PM subset. The fixed PMBASE must match the FADT. */
    if (device == &bus->fixed[3]) {
        if (offset == 0x40u) return APP_RUNOS_BOARD_PM_BASE | 1u;
        if (offset == 0x80u) return bus->power->decode;
    }
    switch (offset) {
    case 0x00u: return device->identity;
    case 0x04u: return device->command;
    case 0x08u: return device->class_revision;
    case 0x0cu: return device->cache_line;
    case 0x2cu: return device->subsystem;
    case 0x3cu: return device->line | (device->interrupt ? 0x100u : 0u);
    default: return 0u;
    }
}

static lib_status app_runos_board_set_command(app_runos_board_pci_bus *bus, app_runos_board_pci_function *device, lib_u8 command)
{
    lib_u8 supported = device->master_capable ? 4u : 0u;
    for (lib_u32 i = 0; i < 6u; ++i) {
        app_runos_board_pci_bar *bar = &device->bars[i];
        if (!bar->bytes) continue;
        supported |= bar->io ? 1u : 2u;
        const lib_status status = app_runos_board_pci_move(bus, bar, bar->base, command);
        if (status != LIB_STATUS_OK) return status;
    }
    device->command = command & supported;
    return LIB_STATUS_OK;
}

static lib_status app_runos_board_write_data(void *owner, lib_u16 port, lib_u8 bytes, lib_u32 value)
{
    app_runos_board_pci_bus *bus = owner;
    app_runos_board_pci_function *device = app_runos_board_selected(bus);
    const lib_u32 offset = bus->address & 0xfcu;
    const lib_u32 lane = port - APP_RUNOS_BOARD_PCI_DATA;
    if (!device || lane + bytes > 4u) return LIB_STATUS_OK;
    if (offset >= 0x10u && offset < 0x28u) {
        app_runos_board_pci_bar *bar = &device->bars[(offset - 0x10u) / 4u];
        const lib_u32 mask = (LIB_UINT32_MAX >> (32u - bytes * 8u)) << (lane * 8u);
        const lib_u32 merged = (bar->base & ~mask) | ((value << (lane * 8u)) & mask);
        return app_runos_board_pci_move(bus, bar, merged, device->command);
    }
    if (lane) return LIB_STATUS_OK;
    if (device == &bus->fixed[3] && offset == 0x80u) bus->power->decode = value & 1u;
    if (offset == 0x04u) return app_runos_board_set_command(bus, device, (lib_u8)value);
    if (offset == 0x0cu) device->cache_line = (lib_u8)value;
    if (offset == 0x3cu && device->wired_irq) device->line = (lib_u8)value;
    return LIB_STATUS_OK;
}

static lib_status app_runos_board_read_lane(void *owner, lib_u16 port, lib_u64 tick, lib_u32 *value)
{
    const app_runos_board_pci_bus *bus = owner;
    const lib_u32 word = port < APP_RUNOS_BOARD_PCI_DATA ? bus->address : app_runos_board_configuration(bus, bus->address & 0xfcu);
    (void)tick;
    *value = (word >> ((port & 3u) * 8u)) & 0xffu;
    return LIB_STATUS_OK;
}

static lib_status app_runos_board_select_address(void *owner, lib_u16 port, lib_u8 bytes, lib_u32 value)
{
    app_runos_board_pci_bus *bus = owner;
    (void)port;
    if (bytes == 4u) bus->address = value & 0x80fffffcu;
    return LIB_STATUS_OK;
}

static void app_runos_board_collect_resources(app_runos_board_pci_bus *bus)
{
    bus->resources = LIB_NULL;
    for (lib_u32 i = 0; i < 32u; ++i) {
        if (!bus->slots[i]) continue;
        for (lib_u32 j = 0; j < 6u; ++j) {
            app_runos_board_pci_bar *bar = &bus->slots[i]->bars[j];
            if (!bar->bytes) continue;
            bar->next = bus->resources;
            bus->resources = bar;
        }
    }
}

lib_status app_runos_board_pci_install(x86_core_base_machine_context *core, app_runos_board_pci_bus *bus)
{
    lib_status status = x86_core_base_machine_get_memory_bytes(core, &bus->memory_bytes);
    if (status != LIB_STATUS_OK) return status;
    bus->core = core;
    bus->fixed[0].identity = 0x00015255u;
    bus->fixed[0].class_revision = 0x06000001u;
    bus->fixed[2].identity = 0x00035255u;
    bus->fixed[2].class_revision = 0x06010001u;
    bus->slots[0] = &bus->fixed[0];
    bus->slots[2] = &bus->fixed[2];
    if (bus->power) {
        bus->fixed[3].identity = 0x71138086u;
        bus->fixed[3].class_revision = 0x06800003u;
        bus->fixed[3].wired_irq = APP_RUNOS_BOARD_SCI_IRQ;
        bus->slots[4] = &bus->fixed[3];
    }
    app_runos_board_collect_resources(bus);
    status = app_runos_board_pci_reset(bus);
    if (status != LIB_STATUS_OK) return status;
    status = app_runos_board_pci_ports(bus);
    if (status != LIB_STATUS_OK) return status;

    /* Split reads only. CF8 dword writes must not reach the CF9 reset port. */
    x86_core_base_machine_port_route routes[13] = {0};
    for (lib_u16 i = 0; i < 8u; ++i) {
        routes[i].address = (lib_u16)(APP_RUNOS_BOARD_PCI_ADDRESS + i);
        routes[i].owner = bus;
        routes[i].read = app_runos_board_read_lane;
        routes[i].byte_lane_end = i < 4u ? APP_RUNOS_BOARD_PCI_DATA : APP_RUNOS_BOARD_PCI_DATA + 4u;
    }
    routes[8] = (x86_core_base_machine_port_route){
        .address = APP_RUNOS_BOARD_PCI_ADDRESS, .owner = bus, .write = app_runos_board_select_address
    };
    for (lib_u16 i = 0; i < 4u; ++i)
        routes[9u + i] = (x86_core_base_machine_port_route){
            .address = (lib_u16)(APP_RUNOS_BOARD_PCI_DATA + i), .owner = bus, .write = app_runos_board_write_data
        };
    return x86_core_base_machine_install_port_routes(core, routes, 13u);
}
