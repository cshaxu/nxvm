#ifndef X86_CORE_WHP_STORE_H
#define X86_CORE_WHP_STORE_H

#include "x86-core-base/executor_interface.h"
#include "x86-core-base/cpu/decode_interface.h"
#include <winhvplatform.h>

/* Live pointers are usable only while the VP has not run
 * and the exact paging entries and memory map remain unchanged. */
typedef struct x86_core_whp_translation {
    const lib_u8 *directory;
    const lib_u8 *table;
    const lib_u8 *pointer;
    lib_u64 pointer_value, directory_value, table_value;
    lib_u32 physical, linear;
    WHV_TRANSLATE_GVA_FLAGS access;
    x86_core_base_region region;
} x86_core_whp_translation;

enum { X86_CORE_WHP_STORE_IP = 8, X86_CORE_WHP_STORE_FLAGS };

typedef struct x86_core_whp_access_proof {
    lib_u32 frame, cr0, cr3, cr4, directory, table;
    WHV_TRANSLATE_GVA_FLAGS access;
} x86_core_whp_access_proof;

typedef struct x86_core_whp_origin {
    lib_u32 ip, costly_ip, tail_ip, tail_accumulator;
    lib_u16 port, costly_remaining;
    lib_u16 penalty;
    lib_u8 cooldown, tail_delay;
    lib_bool productive;
} x86_core_whp_origin;

/* Only syntax survives a VP entry. Never retain a fetched operand. */
typedef struct x86_core_whp_layout {
    lib_u64 bytes;
    x86_core_base_cpu_decode_instruction shape;
    lib_bool real;
} x86_core_whp_layout;

typedef struct x86_core_whp_proof_pair {
    x86_core_whp_access_proof slot[2];
    lib_u8 recent;
} x86_core_whp_proof_pair;

typedef struct x86_core_whp_store {
    struct {
        x86_core_whp_layout slot[2];
        lib_u8 recent;
    } layouts[256];
    x86_core_whp_proof_pair proofs[64];
    lib_u32 remaining;
    /* Lossy site hints select probes only. Never reuse bytes or mappings. */
    lib_u16 defer_probe, defer_port, delay[128];
    lib_u8 recent[64];
    x86_core_whp_origin origin[128];
    lib_u8 site;
    lib_bool scalar_port, partial, real_dx;
    lib_u32 instruction, code_base;
    lib_u16 code_selector;
    lib_bool real;
    lib_u32 destination;
    enum { X86_CORE_WHP_STORE_COPY, X86_CORE_WHP_STORE_FILL, X86_CORE_WHP_STORE_LATCH, X86_CORE_WHP_STORE_SEQUENCE, X86_CORE_WHP_STORE_MASK, X86_CORE_WHP_STORE_SPILL, X86_CORE_WHP_STORE_RELOAD, X86_CORE_WHP_STORE_SCALAR, X86_CORE_WHP_STORE_PAIR } kind;
    lib_bool pending_write, port, after_ins;
    const x86_core_base_port_bus *bus;
    lib_bool (*input_words)(void *owner, lib_u16 port, lib_u32 address, lib_u32 count);
    lib_u8 width, length;
    lib_u8 dest, value, index, counter, input;
    lib_u8 stride, mask;
    lib_u8 *spill;
    lib_u8 loop[18];
    x86_core_whp_translation code, source, target, scratch;
    /* A single PCI helper path spans seven secondary instruction
     * pages. Keep proofs bounded and never evict across staged writes. */
    x86_core_whp_translation code_pages[8], pages[16];
    lib_u8 used, code_count;
    lib_u32 steps, walks, credit, best_ip, best_remaining;
    lib_uptr writable_page;
    const lib_u8 *first_code;
    WHV_REGISTER_VALUE registers[20];
    /* Last completed scalar transfer, distinct from the speculative cursor. */
    WHV_REGISTER_VALUE committed[X86_CORE_WHP_STORE_FLAGS + 1];
    lib_bool dirty;
} x86_core_whp_store;

void x86_core_whp_store_commit(x86_core_whp_store *store);
lib_bool x86_core_whp_store_retire(x86_core_whp_store *store, const WHV_RUN_VP_EXIT_CONTEXT *event,
    const WHV_REGISTER_NAME *names, UINT32 count, const WHV_REGISTER_VALUE *values);
lib_bool x86_core_whp_store_input(x86_core_whp_store *store, WHV_PARTITION_HANDLE partition, lib_u32 end);
lib_status x86_core_whp_store_flush(x86_core_whp_store *store, WHV_PARTITION_HANDLE partition);
void x86_core_whp_store_observe(x86_core_whp_store *store, const WHV_RUN_VP_EXIT_CONTEXT *event);
lib_status x86_core_whp_store_next(x86_core_whp_store *store, WHV_PARTITION_HANDLE partition,
    struct x86_core_base_machine_memory_map *map, const x86_core_base_devices *devices,
    void *owner, lib_bool *completed);

#endif
