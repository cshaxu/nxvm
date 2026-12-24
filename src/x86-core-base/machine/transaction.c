#include "lib/types/memory_interface.h"

#include "x86-core-base/machine/runtime_interface.h"

void x86_core_base_machine_transaction_record(
    x86_core_base_machine_transaction_state *state,
    x86_core_base_machine_transaction_phase phase)
{
    if (state != LIB_NULL && state->trace != LIB_NULL) {
        x86_core_base_machine_transaction_owner owner = state->owner;
        lib_u32 detail = state->detail;

        if (phase >= X86_CORE_BASE_MACHINE_TRANSACTION_PHASE_HOLD_REQUEST) {
            owner = state->hold_owner;
            detail = state->hold_detail;
        }
        state->trace(state->trace_context, owner, state->kind, phase,
            state->address, state->value, detail);
    }
}

void x86_core_base_machine_transaction_reset(x86_core_base_machine_transaction_state *state)
{
    x86_core_base_machine_transaction_trace_callback trace;
    void *trace_context;

    if (state == LIB_NULL) {
        return;
    }
    state->bus_invalidation_seen = LIB_FALSE;
    state->external_cycle = (x86_core_base_machine_external_cycle_state){0};
    x86_core_base_machine_transaction_cancel(state);
    x86_core_base_machine_transaction_hold_release(state, state->hold_owner);
    trace = state->trace;
    trace_context = state->trace_context;
    lib_memory_set(state, 0, sizeof(*state));
    state->trace = trace;
    state->trace_context = trace_context;
}

void x86_core_base_machine_transaction_bind_trace(x86_core_base_machine_transaction_state *state,
    x86_core_base_machine_transaction_trace_callback callback, void *context)
{
    if (state != LIB_NULL) {
        state->trace = callback;
        state->trace_context = context;
    }
}

void x86_core_base_machine_transaction_set_value(x86_core_base_machine_transaction_state *state,
    lib_u32 value)
{
    if (state != LIB_NULL && state->owner != X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_NONE) {
        state->value = value;
    }
}

void x86_core_base_machine_transaction_cancel(x86_core_base_machine_transaction_state *state)
{
    if (state == LIB_NULL || state->owner == X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_NONE) {
        return;
    }
    x86_core_base_machine_transaction_record(state, X86_CORE_BASE_MACHINE_TRANSACTION_PHASE_CANCEL);
    ++state->cancelled_count;
    state->owner = X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_NONE;
}

lib_status x86_core_base_machine_transaction_hold_request(
    x86_core_base_machine_transaction_state *state, x86_core_base_machine_transaction_owner owner,
    lib_u32 detail)
{
    if (state == LIB_NULL || owner == X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_NONE ||
        state->owner != X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_NONE ||
        state->hold_owner != X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_NONE) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    state->hold_owner = owner;
    state->hold_detail = detail;
    state->hold_acknowledged = LIB_FALSE;
    x86_core_base_machine_transaction_record(state,
        X86_CORE_BASE_MACHINE_TRANSACTION_PHASE_HOLD_REQUEST);
    return LIB_STATUS_OK;
}

lib_status x86_core_base_machine_transaction_hold_acknowledge(
    x86_core_base_machine_transaction_state *state, x86_core_base_machine_transaction_owner owner)
{
    if (state == LIB_NULL || owner == X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_NONE ||
        state->owner != X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_NONE ||
        state->hold_owner != owner || state->hold_acknowledged) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    state->hold_acknowledged = LIB_TRUE;
    if (owner == X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_DMA)
        x86_core_base_machine_external_cycle_invalidate(&state->external_cycle);
    x86_core_base_machine_transaction_record(state,
        X86_CORE_BASE_MACHINE_TRANSACTION_PHASE_HOLD_ACKNOWLEDGE);
    return LIB_STATUS_OK;
}

void x86_core_base_machine_transaction_hold_release(
    x86_core_base_machine_transaction_state *state, x86_core_base_machine_transaction_owner owner)
{
    if (state == LIB_NULL || owner == X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_NONE ||
        state->hold_owner != owner ||
        state->owner != X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_NONE) {
        return;
    }
    x86_core_base_machine_transaction_record(state,
        X86_CORE_BASE_MACHINE_TRANSACTION_PHASE_HOLD_RELEASE);
    state->hold_owner = X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_NONE;
    state->hold_detail = 0u;
    state->hold_acknowledged = LIB_FALSE;
}

void x86_core_base_machine_cpu_bus_refresh_pulse(void *core_owner)
{
    x86_core_base_machine_context *machine = core_owner;
    if (machine != LIB_NULL) x86_core_base_machine_external_cycle_invalidate(&machine->transaction.external_cycle);
}
