#ifndef X86_CORE_WHP_STORE_H
#define X86_CORE_WHP_STORE_H

#include "x86-core-base/executor_interface.h"
#include <winhvplatform.h>

/* A successful translation is usable only while the VP has not run
 * and the exact paging entries and memory map remain unchanged. */
typedef struct whp_translation {
    const lib_u8 *directory;
    const lib_u8 *table;
    lib_u32 directory_value;
    lib_u32 table_value;
    lib_u32 physical, linear;
    lib_bool write;
} whp_translation;

typedef struct whp_store {
    lib_u32 remaining;
    lib_u32 instruction, code_base;
    lib_bool real;
    lib_u32 destination;
    enum { STORE_COPY, STORE_FILL, STORE_LATCH, STORE_SEQUENCE, STORE_MASK, STORE_SPILL, STORE_RELOAD, STORE_SCALAR } kind;
    lib_bool pending_write, port;
    const x86_core_port_bus *bus;
    lib_u8 width, length;
    lib_u8 dest, value, index, counter, input;
    lib_u8 stride, mask;
    lib_u8 *spill;
    lib_u8 loop[18];
    whp_translation code, source, target, scratch;
    WHV_REGISTER_VALUE registers[19];
} whp_store;

void whp_store_observe(whp_store *store, const WHV_RUN_VP_EXIT_CONTEXT *event);
lib_status whp_store_next(whp_store *store, WHV_PARTITION_HANDLE partition,
    struct x86_core_memory_map *map, const x86_core_devices *devices,
    void *owner, lib_bool *completed);

#endif
