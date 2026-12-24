#ifndef X86_CORE_BASE_MACHINE_PORT_MAP_INTERFACE_H
#define X86_CORE_BASE_MACHINE_PORT_MAP_INTERFACE_H

#include "x86-core-base/machine/port_interface.h"

typedef struct x86_core_base_machine_port_map x86_core_base_machine_port_map;

/* One private routing table per Machine. The caller owns the transfer
 * latch and keeps each callback context live until removal or teardown. */
x86_core_base_machine_port_map *x86_core_base_machine_port_map_create(void);
void x86_core_base_machine_port_map_destroy(x86_core_base_machine_port_map *map);
lib_status x86_core_base_machine_port_map_install(x86_core_base_machine_port_map *map,
    const x86_core_base_machine_port_route *routes, lib_size count);
lib_status x86_core_base_machine_port_map_register_range(x86_core_base_machine_port_map *map,
    lib_u16 first, lib_u16 last, const x86_core_base_machine_port_provider *provider,
    void *owner);
void x86_core_base_machine_port_map_remove(x86_core_base_machine_port_map *map, const void *owner);
lib_bool x86_core_base_machine_port_map_has_read(const x86_core_base_machine_port_map *map, lib_u16 address);
lib_bool x86_core_base_machine_port_map_has_write(const x86_core_base_machine_port_map *map, lib_u16 address);

/* Only an explicit byte-lane bank splits a transfer. A failed read
 * leaves the incoming latch unchanged. */
lib_status x86_core_base_machine_port_map_read(x86_core_base_machine_port_map *map,
    lib_u16 address, lib_u8 bytes, lib_u64 tick, lib_u32 *latch);
lib_status x86_core_base_machine_port_map_write(x86_core_base_machine_port_map *map,
    lib_u16 address, lib_u8 bytes, lib_u32 value);

#endif
