/* Copyright 2012-2014 Neko. */

#ifndef IBMPC_MACHINE_RUNTIME_DEBUG_H
#define IBMPC_MACHINE_RUNTIME_DEBUG_H

#ifdef __cplusplus
extern "C" {
#endif
#include "lib/types/scalar_interface.h"

#include "x86-core-base/machine/debug_interface.h"
#include "x86-debug/product/protocol_interface.h"

/* Debug completion is product-visible execution metadata, not a second
 * Machine lifecycle.  Common owns pause/resume state for composed runs. */
typedef enum ibmpc_machine_runtime_debug_stop_reason {
    IBMPC_MACHINE_RUNTIME_DEBUG_STOP_NONE,
    IBMPC_MACHINE_RUNTIME_DEBUG_STOP_BREAKPOINT,
    IBMPC_MACHINE_RUNTIME_DEBUG_STOP_TRACE,
    IBMPC_MACHINE_RUNTIME_DEBUG_STOP_WATCHPOINT
} ibmpc_machine_runtime_debug_stop_reason;

typedef struct {
    x86_debug_execution_plan_kind kind;
    lib_u64 remaining;
    lib_u64 executed;
    lib_u32 breakpoint_linear;
    lib_bool completion_pending;
    ibmpc_machine_runtime_debug_stop_reason completion_reason;
    lib_u64 completion_executed;
} ibmpc_machine_runtime_debug_execution_plan;

typedef struct {
    ibmpc_machine_runtime_debug_execution_plan plan;
    x86_core_base_cpu_debug_instruction_observation observation;
    lib_bool observation_valid;
} ibmpc_machine_runtime_debug;

void ibmpc_machine_runtime_debug_initialize(ibmpc_machine_runtime_debug *debug);
void ibmpc_machine_runtime_debug_reset(ibmpc_machine_runtime_debug *debug);
void ibmpc_machine_runtime_debug_refresh(ibmpc_machine_runtime_debug *debug,
    const x86_core_base_cpu_debug_instruction_observation *observation);
void ibmpc_machine_runtime_debug_finalize(ibmpc_machine_runtime_debug *debug);
lib_status ibmpc_machine_runtime_debug_set_execution_plan(ibmpc_machine_runtime_debug *debug,
    const x86_debug_request *request);
void ibmpc_machine_runtime_debug_clear_execution_plan(ibmpc_machine_runtime_debug *debug);
lib_u64 ibmpc_machine_runtime_debug_limit_instruction_budget(
    const ibmpc_machine_runtime_debug *debug, lib_u64 requested);
lib_bool ibmpc_machine_runtime_debug_breakpoint_due(const ibmpc_machine_runtime_debug *debug);
void ibmpc_machine_runtime_debug_complete_breakpoint(ibmpc_machine_runtime_debug *debug);
void ibmpc_machine_runtime_debug_complete_watchpoint(ibmpc_machine_runtime_debug *debug);
void ibmpc_machine_runtime_debug_complete_run(ibmpc_machine_runtime_debug *debug,
    lib_u64 executed);
lib_bool ibmpc_machine_runtime_debug_completion_pending(const ibmpc_machine_runtime_debug *debug,
    ibmpc_machine_runtime_debug_stop_reason *out_reason);
lib_bool ibmpc_machine_runtime_debug_take_completion(ibmpc_machine_runtime_debug *debug,
    ibmpc_machine_runtime_debug_stop_reason *out_reason, lib_u64 *out_executed);

#ifdef __cplusplus
}/*_EOCD_*/
#endif

#endif
