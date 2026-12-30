#include "lib/types/scalar_interface.h"

#include "x86-core-base/machine/machine_interface.h"
#include "lib/base/sync_interface.h"
#include "ibmpc-machine/runtime/display.h"
#include "ibmpc-machine/runtime/fault.h"
#include "ibmpc-machine/runtime/lifecycle.h"
#include "ibmpc-machine/runtime/machine_private.h"
#include "ibmpc-machine/runtime/control.h"
#include "ibmpc-machine/runtime/runner.h"
#include "ibmpc-machine/runtime/waiting.h"
#include "ibmpc-machine/runtime/debug.h"

/* A normal quantum bounds Core work between host control turns without copying the text frame
 * after every guest instruction.  Its tick ceiling is a host-control budget,
 * not a second guest clock or a timing conversion.  Single-step remains
 * exactly one instruction and is therefore not cut short by that ceiling. */
#define IBMPC_MACHINE_RUNTIME_RUNNER_QUANTUM_INSTRUCTIONS 256u
#define IBMPC_MACHINE_RUNTIME_RUNNER_TURBO_QUANTUM_INSTRUCTIONS 4096u

static x86_core_base_machine_run_budget ibmpc_machine_runtime_runner_budget(
    const ibmpc_machine_runtime_instance *session, lib_bool service)
{
    x86_core_base_machine_run_budget budget;
    if (service) {
        /* Keep cancellation latency bounded at both host-service speeds. */
        budget.instructions = 0u;
        budget.ticks = session->construction.core_config.time_axis.ticks_per_second / 1000u;
        if (budget.ticks == 0u) budget.ticks = 1u;
    } else {
        const lib_bool turbo = session->speed == IBMPC_MACHINE_RUNTIME_SPEED_TURBO;
        budget.instructions = ibmpc_machine_runtime_debug_limit_instruction_budget(
            &session->debug, turbo ? IBMPC_MACHINE_RUNTIME_RUNNER_TURBO_QUANTUM_INSTRUCTIONS :
                IBMPC_MACHINE_RUNTIME_RUNNER_QUANTUM_INSTRUCTIONS);
        budget.ticks = turbo ? 0u : IBMPC_MACHINE_RUNTIME_RUNNER_QUANTUM_INSTRUCTIONS;
    }
    const lib_u64 limit = session->construction.profile.output_tick_budget;
    if (limit && (!budget.ticks || budget.ticks > limit)) budget.ticks = limit;
    return budget;
}

void ibmpc_machine_runtime_runner_run(ibmpc_machine_runtime_instance *session)
{
    ibmpc_machine_runtime_executor_state *control = &session->control;
    const ibmpc_machine_runtime_profile_binding *profile = &session->construction.profile;
    const lib_bool service = session->construction.core_config.retirement_time_contract ==
        X86_CORE_BASE_MACHINE_RETIREMENT_TIME_HOST_SERVICE;
    while (ibmpc_machine_runtime_executor_state_is_active(control)) {
        if (session->executor_callback != LIB_NULL)
            session->executor_callback(session->executor_callback_context);
        if (!ibmpc_machine_runtime_executor_state_is_active(control)) break;
        if (profile->output_pump != LIB_NULL) {
            lib_status status = profile->output_pump(profile->context);
            if (status == LIB_STATUS_LIMIT_EXCEEDED && profile->output_wait != LIB_NULL) {
                status = profile->output_wait(profile->context);
                if (status == LIB_STATUS_OK || status == LIB_STATUS_INVALID_STATE) continue;
            }
            if (status != LIB_STATUS_OK) goto failed;
        }
        if (ibmpc_machine_runtime_executor_state_take_reset(control)) {
            lib_status reset_status = ibmpc_machine_runtime_control_reset_at_boundary(session);
            if (ibmpc_machine_runtime_finish_reset(session, reset_status) != LIB_STATUS_OK) goto failed;
        }
        if (!service) {
            ibmpc_machine_runtime_control_refresh_debug(session);
            if (ibmpc_machine_runtime_debug_breakpoint_due(&session->debug)) {
                ibmpc_machine_runtime_debug_complete_breakpoint(&session->debug);
                continue;
            }
        }
        x86_core_base_machine_run_result result;
        const lib_status run_status = x86_core_base_machine_run(session->x86_core_base_machine_context,
            ibmpc_machine_runtime_runner_budget(session, service), &result);
        /* A rejected run need not publish a result. */
        if (run_status != LIB_STATUS_OK || result.reason == X86_CORE_BASE_MACHINE_STOP_FAULT) {
            if (run_status == LIB_STATUS_INTERNAL_ERROR || run_status == LIB_STATUS_OK)
                ibmpc_machine_runtime_fault_capture(session, &result);
            goto failed;
        }
        if (!service) ibmpc_machine_runtime_control_refresh_debug(session);
        if (result.reason == X86_CORE_BASE_MACHINE_STOP_PAUSED &&
            session->debug.observation_valid && session->debug.observation.watch_hit) {
            ibmpc_machine_runtime_debug_complete_watchpoint(&session->debug);
            continue;
        }
        ibmpc_machine_runtime_debug_complete_run(&session->debug, result.executed);
        /* A completed Core quantum is a safe Common rendezvous.  It must
         * precede wall-clock pacing: otherwise Standard can defer a pending
         * pause, reset, or debug completion behind a host wait even though
         * Core is no longer executing. */
        if (session->executor_callback != LIB_NULL)
            session->executor_callback(session->executor_callback_context);
        if (!ibmpc_machine_runtime_executor_state_is_active(control)) break;
        if (ibmpc_machine_runtime_pacing_wait(session) != LIB_STATUS_OK ||
            ibmpc_machine_runtime_publish_display(session, LIB_FALSE) != LIB_STATUS_OK) goto failed;
        if (result.reason == X86_CORE_BASE_MACHINE_STOP_RESET_REQUESTED) {
            /* Core reset the requested processor state before returning. */
            ibmpc_machine_runtime_debug_reset(&session->debug);
        } else if (result.reason == X86_CORE_BASE_MACHINE_STOP_REQUESTED) {
            ibmpc_machine_runtime_control_stop(session);
        } else if (result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT) {
            /* Architectural shutdown is a resident CPU state, not a normal
             * HLT wait and not a Core fault.  End this host run without
             * requesting product stop, so only CPU reset, a qualified NMI,
             * or an explicit board reset can release the chip state. */
            if (result.detail == X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN) {
                ibmpc_machine_runtime_executor_state_stop(control);
                continue;
            }
            lib_bool advanced = LIB_FALSE;
            lib_status time_status = ibmpc_machine_runtime_waiting_advance(
                session, &result, &advanced);

            if (time_status != LIB_STATUS_OK) goto failed;
            if (!advanced) {
                /* Core has no source-qualified deadline to advance.  Yielding
                 * gives host input/control a turn without manufacturing guest
                 * time or restoring the old fixed-delay polling loop. */
                lib_base_sync_yield();
            }
        }
    }
    return;

failed:
    session->runner_failed = LIB_TRUE;
    ibmpc_machine_runtime_executor_state_stop(control);
}
