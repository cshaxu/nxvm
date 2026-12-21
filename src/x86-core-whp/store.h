#ifndef X86_CORE_WHP_STORE_H
#define X86_CORE_WHP_STORE_H

#include "x86-core-base/executor_interface.h"
#include <winhvplatform.h>

/* A successful translation is usable only while the VP has not run
 * and the exact paging entries and memory map remain unchanged. */
typedef struct whp_translation {
    const lib_u8 *directory;
    const lib_u8 *table;
    const lib_u8 *pointer;
    lib_u64 pointer_value, directory_value, table_value;
    lib_u32 physical, linear;
    WHV_TRANSLATE_GVA_FLAGS access;
    x86_core_region region;
} whp_translation;

enum { STORE_IP = 8, STORE_FLAGS };

typedef struct whp_store {
    lib_u32 remaining;
    /* Lossy site hints select probes only. Never reuse bytes or mappings. */
    lib_u8 defer_probe, defer_port, delay[64], tail_delay[64];
    struct { lib_u32 ip; lib_u16 port; } origin[64];
    lib_u32 tail_ip[64];
    lib_u8 site;
    lib_bool scalar_port, partial, real_dx;
    lib_u32 instruction, code_base;
    lib_u16 code_selector;
    lib_bool real;
    lib_u32 destination;
    enum { STORE_COPY, STORE_FILL, STORE_LATCH, STORE_SEQUENCE, STORE_MASK, STORE_SPILL, STORE_RELOAD, STORE_SCALAR, STORE_PAIR } kind;
    lib_bool pending_write, port, after_ins;
    const x86_core_port_bus *bus;
    lib_bool (*input_words)(void *owner, lib_u16 port, lib_u32 address, lib_u32 count);
    lib_u8 width, length;
    lib_u8 dest, value, index, counter, input;
    lib_u8 stride, mask;
    lib_u8 *spill;
    lib_u8 loop[18];
    whp_translation code, source, target, scratch;
    /* A single PCI helper path spans seven secondary instruction
     * pages. Keep proofs bounded and never evict across staged writes. */
    whp_translation code_pages[8], pages[16];
    lib_u8 used, code_count;
    lib_uptr writable_page;
    const lib_u8 *first_code;
    WHV_REGISTER_VALUE registers[20];
    /* Last completed scalar transfer, distinct from the speculative cursor. */
    WHV_REGISTER_VALUE committed[STORE_FLAGS + 1];
    lib_bool dirty;
} whp_store;

void whp_store_commit(whp_store *store);
lib_bool whp_store_retire(whp_store *store, const WHV_RUN_VP_EXIT_CONTEXT *event,
    const WHV_REGISTER_NAME *names, UINT32 count, const WHV_REGISTER_VALUE *values);
lib_bool whp_store_input(whp_store *store, WHV_PARTITION_HANDLE partition, lib_u32 end);
lib_status whp_store_flush(whp_store *store, WHV_PARTITION_HANDLE partition);
void whp_store_observe(whp_store *store, const WHV_RUN_VP_EXIT_CONTEXT *event);
lib_status whp_store_next(whp_store *store, WHV_PARTITION_HANDLE partition,
    struct x86_core_memory_map *map, const x86_core_devices *devices,
    void *owner, lib_bool *completed);

#endif
