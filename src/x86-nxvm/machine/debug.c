#include "lib/types/memory_interface.h"
#include "x86-nxvm/machine/debug.h"

void x86_nxvm_machine_debug_initialize(t_debug *debug)
{
    if (debug != LIB_NULL) lib_memory_set(debug, 0, sizeof(*debug));
}

void x86_nxvm_machine_debug_reset(t_debug *debug)
{
    if (debug == LIB_NULL) return;
    lib_memory_set(&debug->plan, 0, sizeof(debug->plan));
    lib_memory_set(&debug->observation, 0, sizeof(debug->observation));
    debug->observation_valid = LIB_FALSE;
}

void x86_nxvm_machine_debug_refresh(t_debug *debug,
    const x86_core_cpu_debug_instruction_observation *observation)
{
    if (debug == LIB_NULL || observation == LIB_NULL) return;
    debug->observation = *observation;
    debug->observation_valid = LIB_TRUE;
}

void x86_nxvm_machine_debug_finalize(t_debug *debug)
{
    (void)debug;
}

lib_status x86_nxvm_machine_debug_set_execution_plan(t_debug *debug,
    const x86_debug_request *request)
{
    if (debug == LIB_NULL || request == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (request->execution_kind != X86_DEBUG_EXECUTION_TRACE &&
        request->execution_kind != X86_DEBUG_EXECUTION_BREAK_REAL &&
        request->execution_kind != X86_DEBUG_EXECUTION_BREAK_LINEAR)
        return LIB_STATUS_INVALID_ARGUMENT;
    if (request->execution_kind == X86_DEBUG_EXECUTION_TRACE &&
        request->instruction_count == 0u) return LIB_STATUS_INVALID_ARGUMENT;
    debug->plan = (t_debug_execution_plan) {
        .kind = request->execution_kind,
        .remaining = request->instruction_count,
        .breakpoint_linear = request->address
    };
    return LIB_STATUS_OK;
}

void x86_nxvm_machine_debug_clear_execution_plan(t_debug *debug)
{
    if (debug != LIB_NULL) lib_memory_set(&debug->plan, 0, sizeof(debug->plan));
}

lib_u64 x86_nxvm_machine_debug_limit_instruction_budget(
    const t_debug *debug, lib_u64 requested)
{
    if (debug == LIB_NULL || requested == 0u) return requested;
    if (debug->plan.kind == X86_DEBUG_EXECUTION_TRACE &&
        debug->plan.remaining < requested) return debug->plan.remaining;
    if (debug->plan.kind == X86_DEBUG_EXECUTION_BREAK_REAL ||
        debug->plan.kind == X86_DEBUG_EXECUTION_BREAK_LINEAR)
        return 1u;
    return requested;
}

lib_bool x86_nxvm_machine_debug_breakpoint_due(const t_debug *debug)
{
    if (debug == LIB_NULL || !debug->observation_valid ||
        (debug->plan.kind != X86_DEBUG_EXECUTION_BREAK_REAL &&
         debug->plan.kind != X86_DEBUG_EXECUTION_BREAK_LINEAR)) return LIB_FALSE;
    return debug->observation.cs_base + debug->observation.eip ==
        debug->plan.breakpoint_linear;
}

void x86_nxvm_machine_debug_complete_breakpoint(t_debug *debug)
{
    if (debug == LIB_NULL || (debug->plan.kind !=
        X86_DEBUG_EXECUTION_BREAK_REAL && debug->plan.kind !=
        X86_DEBUG_EXECUTION_BREAK_LINEAR)) return;
    debug->plan.completion_pending = LIB_TRUE;
    debug->plan.completion_reason = X86_NXVM_MACHINE_DEBUG_STOP_BREAKPOINT;
    debug->plan.completion_executed = debug->plan.executed;
    debug->plan.kind = X86_DEBUG_EXECUTION_NONE;
}

void x86_nxvm_machine_debug_complete_watchpoint(t_debug *debug)
{
    lib_u64 executed;

    if (debug == LIB_NULL || !debug->observation_valid ||
        !debug->observation.watch_hit) return;
    executed = debug->plan.executed;
    debug->plan = (t_debug_execution_plan) {
        .completion_pending = LIB_TRUE,
        .completion_reason = X86_NXVM_MACHINE_DEBUG_STOP_WATCHPOINT,
        .completion_executed = executed
    };
}

void x86_nxvm_machine_debug_complete_run(t_debug *debug, lib_u64 executed)
{
    if (debug == LIB_NULL || executed == 0u) return;
    if (debug->plan.kind == X86_DEBUG_EXECUTION_BREAK_REAL ||
        debug->plan.kind == X86_DEBUG_EXECUTION_BREAK_LINEAR) {
        debug->plan.executed += executed;
        return;
    }
    if (debug->plan.kind != X86_DEBUG_EXECUTION_TRACE) return;
    debug->plan.executed += executed;
    if (executed < debug->plan.remaining) {
        debug->plan.remaining -= executed;
        return;
    }
    debug->plan.completion_pending = LIB_TRUE;
    debug->plan.completion_reason = X86_NXVM_MACHINE_DEBUG_STOP_TRACE;
    debug->plan.completion_executed = debug->plan.executed;
    debug->plan.kind = X86_DEBUG_EXECUTION_NONE;
}

lib_bool x86_nxvm_machine_debug_completion_pending(const t_debug *debug,
    x86_nxvm_machine_debug_stop_reason *out_reason)
{
    if (debug == LIB_NULL || out_reason == LIB_NULL ||
        !debug->plan.completion_pending) return LIB_FALSE;
    *out_reason = debug->plan.completion_reason;
    return LIB_TRUE;
}

lib_bool x86_nxvm_machine_debug_take_completion(t_debug *debug,
    x86_nxvm_machine_debug_stop_reason *out_reason, lib_u64 *out_executed)
{
    if (debug == LIB_NULL || out_reason == LIB_NULL || out_executed == LIB_NULL ||
        !debug->plan.completion_pending) return LIB_FALSE;
    *out_reason = debug->plan.completion_reason;
    *out_executed = debug->plan.completion_executed;
    debug->plan.completion_pending = LIB_FALSE;
    debug->plan.completion_reason = X86_NXVM_MACHINE_DEBUG_STOP_NONE;
    debug->plan.completion_executed = 0u;
    return LIB_TRUE;
}
