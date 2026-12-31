#include "pci_interface.h"
#include "resources_interface.h"
#include "x86-core-base/machine/memory_interface.h"

/* Only populated I/O endpoints claim this board aperture, at construction.
 * Live BAR writes change decoding without rebuilding Machine's port map. */
static app_runos_board_pci_bar *app_runos_board_lookup(app_runos_board_pci_bus *bus, lib_u16 port)
{
    for (app_runos_board_pci_bar *entry = bus->resources; entry; entry = entry->next) {
        if (entry->io && entry->enabled && port - entry->base < entry->bytes) return entry;
    }
    return LIB_NULL;
}

static lib_status app_runos_board_io_read(void *owner, lib_u16 port, lib_u64 tick, lib_u32 *value)
{
    app_runos_board_pci_bar *bar = app_runos_board_lookup(owner, port);
    if (bar && bar->ports.read) return bar->ports.read(bar->owner, port, tick, value);
    *value = LIB_UINT32_MAX;
    return LIB_STATUS_OK;
}

static lib_status app_runos_board_io_write(void *owner, lib_u16 port, lib_u8 bytes, lib_u32 value)
{
    app_runos_board_pci_bar *bar = app_runos_board_lookup(owner, port);
    if (bar && bar->ports.write && port - bar->base + bytes <= bar->bytes)
        return bar->ports.write(bar->owner, port, bytes, value);
    return LIB_STATUS_OK;
}

lib_status app_runos_board_pci_ports(app_runos_board_pci_bus *bus)
{
    const x86_core_base_machine_port_provider provider = {.read = app_runos_board_io_read, .write = app_runos_board_io_write};
    for (app_runos_board_pci_bar *entry = bus->resources; entry; entry = entry->next) {
        if (entry->io)
            return x86_core_base_machine_install_port_provider(bus->core,
                APP_RUNOS_BOARD_PCI_IO_FIRST, APP_RUNOS_BOARD_PCI_IO_LAST, &provider, bus);
    }
    return LIB_STATUS_OK;
}

static lib_bool app_runos_board_available(const app_runos_board_pci_bus *bus, const app_runos_board_pci_bar *bar, lib_u32 base)
{
    const lib_u32 last = base + (bar->bytes - 1u);
    if (bar->io) {
        if (base < APP_RUNOS_BOARD_PCI_IO_FIRST || last > APP_RUNOS_BOARD_PCI_IO_LAST) return LIB_FALSE;
    } else if (base < bus->memory_bytes || base < APP_RUNOS_BOARD_PCI_FIRST || last > APP_RUNOS_BOARD_PCI_LAST) {
        return LIB_FALSE;
    }

    for (const app_runos_board_pci_bar *other = bus->resources; other; other = other->next) {
        if (other == bar || !other->enabled || other->io != bar->io) continue;
        if (other->base <= last && base <= other->base + (other->bytes - 1u))
            return LIB_FALSE;
    }
    return LIB_TRUE;
}

/* Guest programming is readable even outside the aperture. A conflicting
 * request never steals another device's active decode. Rewrite to retry. */
lib_status app_runos_board_pci_move(app_runos_board_pci_bus *bus, app_runos_board_pci_bar *bar, lib_u32 value,
    lib_u8 command)
{
    if (!bar->bytes) return LIB_STATUS_OK;
    const lib_u32 base = value & ~(bar->bytes - 1u);
    const lib_bool enabled = (command & (bar->io ? 1u : 2u)) && app_runos_board_available(bus, bar, base);
    if (!bar->io && (enabled || bar->enabled)) {
        const lib_u32 decoded = bar->decoded_bytes ? bar->decoded_bytes : bar->bytes;
        const lib_status status = x86_core_base_machine_set_memory_device_range(bus->core,
            bar->owner, enabled ? base : 0u, enabled ? decoded : 0u);
        if (status != LIB_STATUS_OK) return status;
    }
    bar->base = base;
    if (enabled != bar->enabled && bar->decode_changed)
        bar->decode_changed(bar->owner, enabled);
    bar->enabled = enabled;
    return LIB_STATUS_OK;
}
