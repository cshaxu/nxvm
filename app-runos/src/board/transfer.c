#include "pci_interface.h"
#include "resources_interface.h"

/* RunOS has two identity RAM extents. Exclude the whole VGA/shadow/ROM
 * hole even if an inactive device would let CPU accesses reach RAM.
 * A masked CPU view cannot prove an identity DMA transaction. */
lib_status runos_pci_transfer(const runos_pci_bus *bus, const runos_pci_function *device,
    lib_u32 address, void *buffer, lib_size bytes, x86_core_machine_memory_access access)
{
    if (!(device->command & 4u)) return LIB_STATUS_INVALID_STATE;
    if (address >= RUNOS_MEMORY_BYTES || bytes > RUNOS_MEMORY_BYTES - address)
        return LIB_STATUS_UNSUPPORTED;
    if (address < 0x100000u && address + bytes > 0xa0000u)
        return LIB_STATUS_UNSUPPORTED;

    lib_u32 mask;
    lib_status status = x86_core_machine_observe_address_clear_mask(bus->core, &mask);
    if (status != LIB_STATUS_OK) return status;
    if (mask) return LIB_STATUS_UNSUPPORTED;

    x86_core_machine_memory_route route;
    status = x86_core_machine_memory_query(bus->core, address, bytes, access, &route);
    if (status != LIB_STATUS_OK) return status;
    if (route != X86_CORE_MACHINE_MEMORY_ROUTE_ORDINARY_RAM) return LIB_STATUS_UNSUPPORTED;
    if (access == X86_CORE_MACHINE_MEMORY_ACCESS_WRITE)
        return x86_core_machine_memory_write(bus->core, address, buffer, bytes);
    return x86_core_machine_memory_read(bus->core, address, buffer, bytes);
}
