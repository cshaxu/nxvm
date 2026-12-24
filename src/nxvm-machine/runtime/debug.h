/* Copyright 2012-2014 Neko. */

#ifndef NXVM_MACHINE_RUNTIME_DEBUG_H
#define NXVM_MACHINE_RUNTIME_DEBUG_H

#ifdef __cplusplus
extern "C" {
#endif
#include "lib/types/scalar_interface.h"

#include "x86-core-base/machine/debug_interface.h"
#include "x86-debug/product/protocol_interface.h"

/* Debug completion is product-visible execution metadata, not a second
 * Machine lifecycle.  Common owns pause/resume state for composed runs. */
typedef enum nxvm_machine_runtime_debug_stop_reason {
    NXVM_MACHINE_RUNTIME_DEBUG_STOP_NONE,
    NXVM_MACHINE_RUNTIME_DEBUG_STOP_BREAKPOINT,
    NXVM_MACHINE_RUNTIME_DEBUG_STOP_TRACE,
    NXVM_MACHINE_RUNTIME_DEBUG_STOP_WATCHPOINT
} nxvm_machine_runtime_debug_stop_reason;

typedef struct {
    x86_debug_execution_plan_kind kind;
    lib_u64 remaining;
    lib_u64 executed;
    lib_u32 breakpoint_linear;
    lib_bool completion_pending;
    nxvm_machine_runtime_debug_stop_reason completion_reason;
    lib_u64 completion_executed;
} nxvm_machine_runtime_debug_execution_plan;

typedef struct {
    nxvm_machine_runtime_debug_execution_plan plan;
    x86_core_base_cpu_debug_instruction_observation observation;
    lib_bool observation_valid;
} nxvm_machine_runtime_debug;

void nxvm_machine_runtime_debug_initialize(nxvm_machine_runtime_debug *debug);
void nxvm_machine_runtime_debug_reset(nxvm_machine_runtime_debug *debug);
void nxvm_machine_runtime_debug_refresh(nxvm_machine_runtime_debug *debug,
    const x86_core_base_cpu_debug_instruction_observation *observation);
void nxvm_machine_runtime_debug_finalize(nxvm_machine_runtime_debug *debug);
lib_status nxvm_machine_runtime_debug_set_execution_plan(nxvm_machine_runtime_debug *debug,
    const x86_debug_request *request);
void nxvm_machine_runtime_debug_clear_execution_plan(nxvm_machine_runtime_debug *debug);
lib_u64 nxvm_machine_runtime_debug_limit_instruction_budget(
    const nxvm_machine_runtime_debug *debug, lib_u64 requested);
lib_bool nxvm_machine_runtime_debug_breakpoint_due(const nxvm_machine_runtime_debug *debug);
void nxvm_machine_runtime_debug_complete_breakpoint(nxvm_machine_runtime_debug *debug);
void nxvm_machine_runtime_debug_complete_watchpoint(nxvm_machine_runtime_debug *debug);
void nxvm_machine_runtime_debug_complete_run(nxvm_machine_runtime_debug *debug,
    lib_u64 executed);
lib_bool nxvm_machine_runtime_debug_completion_pending(const nxvm_machine_runtime_debug *debug,
    nxvm_machine_runtime_debug_stop_reason *out_reason);
lib_bool nxvm_machine_runtime_debug_take_completion(nxvm_machine_runtime_debug *debug,
    nxvm_machine_runtime_debug_stop_reason *out_reason, lib_u64 *out_executed);

#ifdef __cplusplus
}/*_EOCD_*/
#endif

#endif
