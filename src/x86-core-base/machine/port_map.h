/* Copyright 2012-2014 Neko. */

#ifndef X86_CORE_BASE_MACHINE_PORT_MAP_H
#define X86_CORE_BASE_MACHINE_PORT_MAP_H

#include "x86-core-base/machine/port_map_interface.h"

#define X86_CORE_BASE_MACHINE_PORT_COUNT 0x10000
#define X86_CORE_BASE_MACHINE_PORT_BUCKET_COUNT 256u

typedef struct x86_core_base_machine_port_map_entry
    x86_core_base_machine_port_map_entry;

struct x86_core_base_machine_port_map {
    x86_core_base_machine_port_map_entry *buckets[X86_CORE_BASE_MACHINE_PORT_BUCKET_COUNT];
    x86_core_base_machine_port_map_entry *last[2][X86_CORE_BASE_MACHINE_PORT_BUCKET_COUNT];
};

void x86_core_base_machine_port_map_finalize(x86_core_base_machine_port_map *port);

#endif
