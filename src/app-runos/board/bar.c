#include "pci_interface.h"
#include "resources_interface.h"
#include "x86-core-base/machine/memory_interface.h"

/* Only populated I/O endpoints claim this board aperture, at construction.
 * Live BAR writes change decoding without rebuilding Machine's port map. */
static runos_pci_bar *lookup(runos_pci_bus *bus, lib_u16 port)
{
    for (runos_pci_bar *entry = bus->resources; entry; entry = entry->next) {
        if (entry->io && entry->enabled && port - entry->base < entry->bytes) return entry;
    }
    return LIB_NULL;
}

static lib_status io_read(void *owner, lib_u16 port, lib_u64 tick, lib_u32 *value)
{
    runos_pci_bar *bar = lookup(owner, port);
    if (bar && bar->ports.read) return bar->ports.read(bar->owner, port, tick, value);
    *value = LIB_UINT32_MAX;
    return LIB_STATUS_OK;
}

static lib_status io_write(void *owner, lib_u16 port, lib_u8 bytes, lib_u32 value)
{
    runos_pci_bar *bar = lookup(owner, port);
    if (bar && bar->ports.write && port - bar->base + bytes <= bar->bytes)
        return bar->ports.write(bar->owner, port, bytes, value);
    return LIB_STATUS_OK;
}

lib_status runos_pci_ports(runos_pci_bus *bus)
{
    const x86_core_base_machine_port_provider provider = {.read = io_read, .write = io_write};
    for (runos_pci_bar *entry = bus->resources; entry; entry = entry->next) {
        if (entry->io)
            return x86_core_base_machine_install_port_provider(bus->core,
                RUNOS_PCI_IO_FIRST, RUNOS_PCI_IO_LAST, &provider, bus);
    }
    return LIB_STATUS_OK;
}

static lib_bool available(const runos_pci_bus *bus, const runos_pci_bar *bar, lib_u32 base)
{
    const lib_u32 last = base + (bar->bytes - 1u);
    if (bar->io) {
        if (base < RUNOS_PCI_IO_FIRST || last > RUNOS_PCI_IO_LAST) return LIB_FALSE;
    } else if (base < RUNOS_PCI_FIRST || last > RUNOS_PCI_LAST) {
        return LIB_FALSE;
    }

    for (const runos_pci_bar *other = bus->resources; other; other = other->next) {
        if (other == bar || !other->enabled || other->io != bar->io) continue;
        if (other->base <= last && base <= other->base + (other->bytes - 1u))
            return LIB_FALSE;
    }
    return LIB_TRUE;
}

/* Guest programming is readable even outside the aperture. A conflicting
 * request never steals another device's active decode. Rewrite to retry. */
lib_status runos_pci_move(runos_pci_bus *bus, runos_pci_bar *bar, lib_u32 value,
    lib_u8 command)
{
    if (!bar->bytes) return LIB_STATUS_OK;
    const lib_u32 base = value & ~(bar->bytes - 1u);
    const lib_bool enabled = (command & (bar->io ? 1u : 2u)) && available(bus, bar, base);
    if (!bar->io && (enabled || bar->enabled)) {
        const lib_status status = x86_core_base_machine_set_memory_device_range(bus->core,
            bar->owner, enabled ? base : 0u, enabled ? bar->bytes : 0u);
        if (status != LIB_STATUS_OK) return status;
    }
    bar->base = base;
    if (enabled != bar->enabled && bar->decode_changed)
        bar->decode_changed(bar->owner, enabled);
    bar->enabled = enabled;
    return LIB_STATUS_OK;
}
