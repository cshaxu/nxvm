#include "lib/types/scalar_interface.h"
#include "nxvm-machine/runtime/debug.h"

static lib_bool nxvm_machine_test_runtime_trace_budgets(void)
{
    static const lib_u64 counts[] = {1u, 10u, 4096u};
    nxvm_machine_runtime_debug debug;
    nxvm_machine_runtime_debug_stop_reason reason;
    lib_u64 executed;

    for (lib_size index = 0u; index < sizeof(counts) / sizeof(counts[0]); ++index) {
        x86_debug_request request = {
            .execution_kind = X86_DEBUG_EXECUTION_TRACE,
            .instruction_count = counts[index]
        };
        nxvm_machine_runtime_debug_initialize(&debug);
        if (nxvm_machine_runtime_debug_set_execution_plan(&debug, &request) != LIB_STATUS_OK ||
            nxvm_machine_runtime_debug_limit_instruction_budget(&debug, 8192u) != counts[index])
            return LIB_FALSE;
        nxvm_machine_runtime_debug_complete_run(&debug, 0u);
        if (nxvm_machine_runtime_debug_completion_pending(&debug, &reason)) return LIB_FALSE;
        if (counts[index] > 1u) {
            nxvm_machine_runtime_debug_complete_run(&debug, counts[index] - 1u);
            if (nxvm_machine_runtime_debug_completion_pending(&debug, &reason) ||
                nxvm_machine_runtime_debug_limit_instruction_budget(&debug, 8192u) != 1u)
                return LIB_FALSE;
        }
        nxvm_machine_runtime_debug_complete_run(&debug, 1u);
        if (!nxvm_machine_runtime_debug_completion_pending(&debug, &reason) ||
            reason != NXVM_MACHINE_RUNTIME_DEBUG_STOP_TRACE ||
            !nxvm_machine_runtime_debug_take_completion(&debug, &reason, &executed) ||
            executed != counts[index] ||
            nxvm_machine_runtime_debug_take_completion(&debug, &reason, &executed))
            return LIB_FALSE;
    }
    return LIB_TRUE;
}

static lib_bool nxvm_machine_test_runtime_breakpoints(void)
{
    static const x86_debug_execution_plan_kind kinds[] = {
        X86_DEBUG_EXECUTION_BREAK_REAL, X86_DEBUG_EXECUTION_BREAK_LINEAR
    };
    nxvm_machine_runtime_debug debug;
    nxvm_machine_runtime_debug_stop_reason reason;
    lib_u64 executed;
    x86_core_base_cpu_debug_instruction_observation observation = {
        .cs_base = 0x1000u, .eip = 0x20u
    };

    for (lib_size index = 0u; index < sizeof(kinds) / sizeof(kinds[0]); ++index) {
        x86_debug_request request = {
            .execution_kind = kinds[index], .address = 0x1020u
        };
        nxvm_machine_runtime_debug_initialize(&debug);
        if (nxvm_machine_runtime_debug_set_execution_plan(&debug, &request) != LIB_STATUS_OK ||
            nxvm_machine_runtime_debug_breakpoint_due(&debug) ||
            nxvm_machine_runtime_debug_limit_instruction_budget(&debug, 256u) != 1u)
            return LIB_FALSE;
        observation.eip = 0x1fu;
        nxvm_machine_runtime_debug_refresh(&debug, &observation);
        if (nxvm_machine_runtime_debug_breakpoint_due(&debug)) return LIB_FALSE;
        nxvm_machine_runtime_debug_complete_run(&debug, 1u);
        observation.eip = 0x20u;
        nxvm_machine_runtime_debug_refresh(&debug, &observation);
        if (!nxvm_machine_runtime_debug_breakpoint_due(&debug)) return LIB_FALSE;
        nxvm_machine_runtime_debug_complete_breakpoint(&debug);
        if (!nxvm_machine_runtime_debug_take_completion(&debug, &reason, &executed) ||
            reason != NXVM_MACHINE_RUNTIME_DEBUG_STOP_BREAKPOINT || executed != 1u)
            return LIB_FALSE;
    }
    return LIB_TRUE;
}

lib_i32 main(void)
{
    nxvm_machine_runtime_debug debug;
    nxvm_machine_runtime_debug_stop_reason reason;
    lib_u64 executed;
    x86_debug_request request = {.execution_kind = X86_DEBUG_EXECUTION_TRACE};
    x86_core_base_cpu_debug_instruction_observation observation = {.watch_hit = LIB_TRUE};

    if (!nxvm_machine_test_runtime_trace_budgets() || !nxvm_machine_test_runtime_breakpoints()) return 1;
    nxvm_machine_runtime_debug_initialize(&debug);
    if (nxvm_machine_runtime_debug_set_execution_plan(&debug, &request) != LIB_STATUS_INVALID_ARGUMENT)
        return 1;
    request.instruction_count = 10u;
    if (nxvm_machine_runtime_debug_set_execution_plan(&debug, &request) != LIB_STATUS_OK) return 1;
    nxvm_machine_runtime_debug_complete_watchpoint(&debug);
    if (nxvm_machine_runtime_debug_completion_pending(&debug, &reason)) return 1;
    nxvm_machine_runtime_debug_refresh(&debug, &observation);
    nxvm_machine_runtime_debug_complete_watchpoint(&debug);
    if (!nxvm_machine_runtime_debug_take_completion(&debug, &reason, &executed) ||
        reason != NXVM_MACHINE_RUNTIME_DEBUG_STOP_WATCHPOINT || executed != 0u) return 1;
    nxvm_machine_runtime_debug_reset(&debug);
    if (debug.observation_valid || nxvm_machine_runtime_debug_completion_pending(&debug, &reason) ||
        nxvm_machine_runtime_debug_limit_instruction_budget(&debug, 256u) != 256u) return 1;
    return 0;
}
