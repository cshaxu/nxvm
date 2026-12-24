#ifndef X86_CORE_BASE_MACHINE_TRANSACTION_H
#define X86_CORE_BASE_MACHINE_TRANSACTION_H
#include "lib/types/scalar_interface.h"
#include "x86-core-base/processor_interface.h"
#include "x86-core-base/machine/trace_interface.h"


#ifdef __cplusplus
extern "C" {
#endif

typedef enum x86_core_base_machine_transaction_phase {
    X86_CORE_BASE_MACHINE_TRANSACTION_PHASE_BEGIN = 1,
    X86_CORE_BASE_MACHINE_TRANSACTION_PHASE_COMMIT,
    X86_CORE_BASE_MACHINE_TRANSACTION_PHASE_CANCEL,
    X86_CORE_BASE_MACHINE_TRANSACTION_PHASE_HOLD_REQUEST,
    X86_CORE_BASE_MACHINE_TRANSACTION_PHASE_HOLD_ACKNOWLEDGE,
    X86_CORE_BASE_MACHINE_TRANSACTION_PHASE_HOLD_RELEASE
} x86_core_base_machine_transaction_phase;

typedef void (*x86_core_base_machine_transaction_trace_callback)(void *context,
    x86_core_base_machine_transaction_owner owner, x86_core_base_machine_transaction_kind kind,
    x86_core_base_machine_transaction_phase phase, lib_u32 address,
    lib_u32 value, lib_u32 detail);

typedef struct x86_core_base_machine_external_cycle_state {
    lib_u32 page_tag;
    lib_u8 page_valid;
    lib_u8 pending_valid;
    x86_core_base_cpu_external_cycle_space pending_space;
    lib_u32 pending_physical;
    lib_u8 pending_bytes;
    lib_u8 pending_write;
    x86_core_base_cpu_memory_access_provenance pending_provenance;
    lib_u8 overlap_valid;
    lib_u32 overlap_next_physical;
} x86_core_base_machine_external_cycle_state;

typedef struct x86_core_base_machine_transaction_state {
    x86_core_base_machine_transaction_owner owner;
    x86_core_base_machine_transaction_kind kind;
    lib_u32 address;
    lib_u32 value;
    lib_u32 detail;
    lib_u64 committed_count;
    lib_u64 cancelled_count;
    x86_core_base_machine_transaction_owner hold_owner;
    lib_u32 hold_detail;
    lib_u8 hold_acknowledged;
    lib_bool bus_invalidation_seen;
    x86_core_base_machine_external_cycle_state external_cycle;
    x86_core_base_machine_transaction_trace_callback trace;
    void *trace_context;
} x86_core_base_machine_transaction_state;

static inline void x86_core_base_machine_external_cycle_invalidate(
    x86_core_base_machine_external_cycle_state *cycle)
{
    cycle->page_valid = LIB_FALSE;
    cycle->pending_valid = LIB_FALSE;
    cycle->overlap_valid = LIB_FALSE;
}

void x86_core_base_machine_transaction_reset(x86_core_base_machine_transaction_state *state);
void x86_core_base_machine_transaction_bind_trace(x86_core_base_machine_transaction_state *state,
    x86_core_base_machine_transaction_trace_callback callback, void *context);
/* Internal trace owner shared by the transaction operations. */
void x86_core_base_machine_transaction_record(x86_core_base_machine_transaction_state *state,
    x86_core_base_machine_transaction_phase phase);

static inline lib_bool x86_core_base_machine_transaction_available(
    const x86_core_base_machine_transaction_state *state, x86_core_base_machine_transaction_owner owner)
{
    return state->owner == X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_NONE &&
        (state->hold_owner == X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_NONE ||
         (state->hold_owner == owner && state->hold_acknowledged));
}

static inline void x86_core_base_machine_transaction_set_access(
    x86_core_base_machine_transaction_state *state, x86_core_base_machine_transaction_kind kind,
    lib_u32 address, lib_u32 value, lib_u32 detail)
{
    state->kind = kind;
    state->address = address;
    state->value = value;
    state->detail = detail;
    state->bus_invalidation_seen = LIB_FALSE;
}

static inline lib_status x86_core_base_machine_transaction_begin(x86_core_base_machine_transaction_state *state,
    x86_core_base_machine_transaction_owner owner, x86_core_base_machine_transaction_kind kind,
    lib_u32 address, lib_u32 value, lib_u32 detail)
{
    if (state == LIB_NULL || owner == X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_NONE ||
        kind < X86_CORE_BASE_MACHINE_TRANSACTION_CPU_MEMORY_READ ||
        kind > X86_CORE_BASE_MACHINE_TRANSACTION_CPU_SPECIAL_CYCLE ||
        !x86_core_base_machine_transaction_available(state, owner)) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    state->owner = owner;
    x86_core_base_machine_transaction_set_access(state, kind, address, value, detail);
    if (state->trace != LIB_NULL)
        x86_core_base_machine_transaction_record(state, X86_CORE_BASE_MACHINE_TRANSACTION_PHASE_BEGIN);
    return LIB_STATUS_OK;
}
void x86_core_base_machine_transaction_set_value(x86_core_base_machine_transaction_state *state,
    lib_u32 value);
static inline void x86_core_base_machine_transaction_commit(x86_core_base_machine_transaction_state *state)
{
    if (state == LIB_NULL || state->owner == X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_NONE) {
        return;
    }
    if (state->trace != LIB_NULL)
        x86_core_base_machine_transaction_record(state, X86_CORE_BASE_MACHINE_TRANSACTION_PHASE_COMMIT);
    ++state->committed_count;
    state->owner = X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_NONE;
}
void x86_core_base_machine_transaction_cancel(x86_core_base_machine_transaction_state *state);
static inline lib_status x86_core_base_machine_transaction_finish(
    x86_core_base_machine_transaction_state *state, lib_status status)
{
    if (status == LIB_STATUS_OK) x86_core_base_machine_transaction_commit(state);
    else x86_core_base_machine_transaction_cancel(state);
    return status;
}
lib_status x86_core_base_machine_transaction_hold_request(
    x86_core_base_machine_transaction_state *state, x86_core_base_machine_transaction_owner owner,
    lib_u32 detail);
lib_status x86_core_base_machine_transaction_hold_acknowledge(
    x86_core_base_machine_transaction_state *state, x86_core_base_machine_transaction_owner owner);
void x86_core_base_machine_transaction_hold_release(
    x86_core_base_machine_transaction_state *state, x86_core_base_machine_transaction_owner owner);

#ifdef __cplusplus
}
#endif

#endif
