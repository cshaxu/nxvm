#include "pci_interface.h"
#include "resources_interface.h"

/* SeaBIOS allocates OHCI queues and MPT replies in writable E-segment shadow
 * RAM. Restrict this extra extent to the corresponding endpoints. */
static lib_status app_runos_board_authorize(const app_runos_board_pci_bus *bus, const app_runos_board_pci_function *device,
    lib_u32 address, lib_size bytes, x86_core_base_machine_memory_access access)
{
    if (!(device->command & 4u)) return LIB_STATUS_INVALID_STATE;
    if (address >= APP_RUNOS_BOARD_MEMORY_BYTES || bytes > APP_RUNOS_BOARD_MEMORY_BYTES - address)
        return LIB_STATUS_UNSUPPORTED;
    if (address < 0x100000u && address + bytes > 0xa0000u &&
        !((device == bus->slots[5] || (device == bus->slots[6] && device->identity == 0x00301000u)) &&
            address >= APP_RUNOS_BOARD_BIOS_BASE && address + bytes <= 0xf0000u))
        return LIB_STATUS_UNSUPPORTED;

    lib_u32 mask;
    lib_status status = x86_core_base_machine_observe_address_clear_mask(bus->core, &mask);
    if (status != LIB_STATUS_OK) return status;
    if (mask) return LIB_STATUS_UNSUPPORTED;

    x86_core_base_machine_memory_route route;
    status = x86_core_base_machine_memory_query(bus->core, address, bytes, access, &route);
    if (status != LIB_STATUS_OK) return status;
    if (route != X86_CORE_BASE_MACHINE_MEMORY_ROUTE_ORDINARY_RAM) return LIB_STATUS_UNSUPPORTED;
    return LIB_STATUS_OK;
}

static lib_status app_runos_board_copy_ram(const app_runos_board_pci_bus *bus, lib_u32 address, void *buffer,
    lib_size bytes, x86_core_base_machine_memory_access access)
{
    if (access == X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE)
        return x86_core_base_machine_memory_write(bus->core, address, buffer, bytes);
    return x86_core_base_machine_memory_read(bus->core, address, buffer, bytes);
}

lib_status app_runos_board_pci_transfer(const app_runos_board_pci_bus *bus, const app_runos_board_pci_function *device,
    lib_u32 address, void *buffer, lib_size bytes, x86_core_base_machine_memory_access access)
{
    lib_status status = app_runos_board_authorize(bus, device, address, bytes, access);
    if (status != LIB_STATUS_OK) return status;
    return app_runos_board_copy_ram(bus, address, buffer, bytes, access);
}

typedef struct app_runos_board_prd {
    lib_u32 address, bytes;
} app_runos_board_prd;

/* Caller keeps the machine stopped through preflight and copy. Snapshot
 * every entry before touching a destination that might alias the table. */
static lib_status app_runos_board_describe(const app_runos_board_pci_bus *bus, const app_runos_board_pci_function *device,
    lib_u32 table, lib_u32 remaining, x86_core_base_machine_memory_access access,
    app_runos_board_prd *spans)
{
    app_runos_board_prd *previous = LIB_NULL;
    lib_u32 room = 0x10000u - (table & 0xffffu);
    if (table & 3u) return LIB_STATUS_INVALID_ARGUMENT;
    while (room >= 8u) {
        lib_u32 entry[2];
        lib_status status = app_runos_board_pci_transfer(bus, device, table, entry, sizeof(entry),
            X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ);
        if (status != LIB_STATUS_OK) return status;

        const lib_u32 count = entry[1] & 0xffffu;
        const lib_u32 bytes = count ? count : 0x10000u;
        if ((entry[0] & 3u) || (entry[1] & 0x7fff0001u) ||
            (entry[0] & 0xffffu) + bytes > 0x10000u || bytes > remaining)
            return LIB_STATUS_INVALID_ARGUMENT;
        status = app_runos_board_authorize(bus, device, entry[0], bytes, access);
        if (status != LIB_STATUS_OK) return status;
        /* Each PRD obeys its own 64 KiB boundary. Only combine adjacent
         * ordinary RAM after both ranges passed device authorization. */
        if (previous && previous->address + previous->bytes == entry[0])
            previous->bytes += bytes;
        else {
            previous = spans++;
            *previous = (app_runos_board_prd){entry[0], bytes};
        }
        remaining -= bytes;
        if (entry[1] & 0x80000000u)
            return remaining ? LIB_STATUS_INVALID_ARGUMENT : LIB_STATUS_OK;
        if (!remaining) break;
        table += 8u;
        room -= 8u;
    }
    return LIB_STATUS_INVALID_ARGUMENT;
}

lib_status app_runos_board_ide_transfer(const app_runos_board_pci_bus *bus, const app_runos_board_pci_function *device,
    lib_u32 table, lib_u8 *buffer, lib_u32 bytes, x86_core_base_machine_memory_access access)
{
    app_runos_board_prd spans[0x10000u / 8u];
    lib_status status = app_runos_board_describe(bus, device, table, bytes, access, spans);
    if (status != LIB_STATUS_OK) return status;
    for (lib_size i = 0; bytes; ++i) {
        const app_runos_board_prd span = spans[i];
        status = app_runos_board_copy_ram(bus, span.address, buffer, span.bytes, access);
        if (status != LIB_STATUS_OK) return status;
        buffer += span.bytes;
        bytes -= span.bytes;
    }
    return LIB_STATUS_OK;
}
