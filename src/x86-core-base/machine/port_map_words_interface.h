#ifndef X86_CORE_BASE_MACHINE_PORT_MAP_WORDS_INTERFACE_H
#define X86_CORE_BASE_MACHINE_PORT_MAP_WORDS_INTERFACE_H

#include "x86-core-base/machine/port_map_interface.h"
#include "x86-core-base/machine/port_words_interface.h"

#ifdef __cplusplus
extern "C" {
#endif

lib_status x86_core_base_machine_port_map_bind_words(x86_core_base_machine_port_map *map, lib_u16 port,
    void *owner, x86_core_base_machine_read_words read);
lib_bool x86_core_base_machine_port_map_read_words(x86_core_base_machine_port_map *map, lib_u16 port,
    lib_u8 *destination, lib_u32 count);

#ifdef __cplusplus
}
#endif
#endif
