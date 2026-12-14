/* Copyright 2012-2014 Neko. */

#ifndef X86_CORE_PORT_MAP_H
#define X86_CORE_PORT_MAP_H

#include "x86-core-base/machine/port_map_interface.h"

#define X86_CORE_PORT_COUNT 0x10000
#define X86_CORE_PORT_BUCKET_COUNT 256u

typedef struct x86_core_port_map_entry
    x86_core_port_map_entry;

typedef struct x86_core_port_map_test_allocation {
    lib_size fail_at;
    lib_size attempts;
} x86_core_port_map_test_allocation;

struct x86_core_port_map {
    x86_core_port_map_entry *buckets[X86_CORE_PORT_BUCKET_COUNT];
    x86_core_port_map_test_allocation *test_allocation;
};

void x86_core_port_map_finalize(x86_core_port_map *port);

#endif
