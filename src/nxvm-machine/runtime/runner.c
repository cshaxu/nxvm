#include "lib/types/scalar_interface.h"

#include "x86-core-base/machine/machine_interface.h"
#include "lib/base/sync_interface.h"
#include "nxvm-machine/runtime/display.h"
#include "nxvm-machine/runtime/fault.h"
#include "nxvm-machine/runtime/lifecycle.h"
#include "nxvm-machine/runtime/machine_private.h"
#include "nxvm-machine/runtime/control.h"
#include "nxvm-machine/runtime/runner.h"
#include "nxvm-machine/runtime/waiting.h"
#include "nxvm-machine/runtime/debug.h"

/* A normal quantum bounds Core work between host control turns without copying the text frame
 * after every guest instruction.  Its tick ceiling is a host-control budget,
 * not a second guest clock or a timing conversion.  Single-step remains
 * exactly one instruction and is therefore not cut short by that ceiling. */
#define NXVM_MACHINE_RUNTIME_RUNNER_QUANTUM_INSTRUCTIONS 256u
#define NXVM_MACHINE_RUNTIME_RUNNER_TURBO_QUANTUM_INSTRUCTIONS 4096u

static void nxvm_machine_runtime_runner_fail(nxvm_machine_runtime_instance *session)
{
    session->runner_failed = LIB_TRUE;
    nxvm_machine_runtime_control_end_run(&session->control);
}

void nxvm_machine_runtime_runner_run(nxvm_machine_runtime_instance *session)
{
    x86_core_base_machine_run_budget budget;
    x86_core_base_machine_run_result result;
    nxvm_machine_runtime_control_state *control;

    if (session == LIB_NULL || session->x86_core_base_machine_context == LIB_NULL) return;
    const lib_bool service = session->construction.core_config.retirement_time_contract ==
        X86_CORE_BASE_MACHINE_RETIREMENT_TIME_HOST_SERVICE;
    control = &session->control;
    while (nxvm_machine_runtime_executor_state_is_active(&control->state)) {
        if (session->executor_callback != LIB_NULL)
            session->executor_callback(session->executor_callback_context);
        if (!nxvm_machine_runtime_executor_state_is_active(&control->state)) break;
        if (session->construction.profile.output_pump != LIB_NULL) {
            lib_status status = session->construction.profile.output_pump(
                session->construction.profile.context);
            if (status == LIB_STATUS_LIMIT_EXCEEDED &&
                session->construction.profile.output_wait != LIB_NULL) {
                status = session->construction.profile.output_wait(
                    session->construction.profile.context);
                if (status == LIB_STATUS_OK || status == LIB_STATUS_INVALID_STATE)
                    continue;
            }
            if (status != LIB_STATUS_OK) {
                nxvm_machine_runtime_runner_fail(session);
                continue;
            }
        }
        if (nxvm_machine_runtime_executor_state_take_reset(&control->state)) {
            lib_status reset_status = nxvm_machine_runtime_control_reset_at_boundary(control);

            if (nxvm_machine_runtime_finish_reset(session, reset_status) != LIB_STATUS_OK) {
                nxvm_machine_runtime_runner_fail(session);
                continue;
            }
        }
        if (service) {
            /* Bound control latency independently of architectural retirement.
             * Both speeds need a finite cancellation interval. */
            budget.instructions = 0u;
            budget.ticks = session->construction.core_config.time_axis.ticks_per_second / 1000u;
            if (budget.ticks == 0u) budget.ticks = 1u;
        } else {
            nxvm_machine_runtime_control_refresh_debug(control);
            if (nxvm_machine_runtime_debug_breakpoint_due(&session->debug)) {
                nxvm_machine_runtime_debug_complete_breakpoint(&session->debug);
                continue;
            }
            budget.instructions = session->speed == NXVM_MACHINE_RUNTIME_SPEED_TURBO ?
                NXVM_MACHINE_RUNTIME_RUNNER_TURBO_QUANTUM_INSTRUCTIONS :
                NXVM_MACHINE_RUNTIME_RUNNER_QUANTUM_INSTRUCTIONS;
            budget.instructions = nxvm_machine_runtime_debug_limit_instruction_budget(
                &session->debug, budget.instructions);
            /* Turbo has no pacing throttle. A profile may bound a quantum to
             * service finite output, without adding a second guest clock. */
            budget.ticks = session->speed == NXVM_MACHINE_RUNTIME_SPEED_TURBO ? 0u :
                NXVM_MACHINE_RUNTIME_RUNNER_QUANTUM_INSTRUCTIONS;
        }
        if (session->construction.profile.output_tick_budget != 0u &&
            (budget.ticks == 0u || budget.ticks > session->construction.profile.output_tick_budget))
            budget.ticks = session->construction.profile.output_tick_budget;
        {
            lib_status run_status = x86_core_base_machine_run(session->x86_core_base_machine_context,
                budget, &result);

            /* A rejected run need not publish a result. */
            if (run_status != LIB_STATUS_OK || result.reason == X86_CORE_BASE_MACHINE_STOP_FAULT) {
                if (run_status == LIB_STATUS_INTERNAL_ERROR || run_status == LIB_STATUS_OK)
                    nxvm_machine_runtime_fault_capture(session, &result);
                nxvm_machine_runtime_runner_fail(session);
                continue;
            }
        }
        if (!service) nxvm_machine_runtime_control_refresh_debug(control);
        if (result.reason == X86_CORE_BASE_MACHINE_STOP_PAUSED &&
            session->debug.observation_valid && session->debug.observation.watch_hit) {
            nxvm_machine_runtime_debug_complete_watchpoint(&session->debug);
            continue;
        }
        nxvm_machine_runtime_debug_complete_run(&session->debug, result.executed);
        /* A completed Core quantum is a safe Common rendezvous.  It must
         * precede wall-clock pacing: otherwise Standard can defer a pending
         * pause, reset, or debug completion behind a host wait even though
         * Core is no longer executing. */
        if (session->executor_callback != LIB_NULL)
            session->executor_callback(session->executor_callback_context);
        if (!nxvm_machine_runtime_executor_state_is_active(&control->state)) break;
        {
            if (nxvm_machine_runtime_pacing_wait(session) != LIB_STATUS_OK) {
                nxvm_machine_runtime_runner_fail(session);
                continue;
            }
        }
        if (nxvm_machine_runtime_publish_display(session, LIB_FALSE) != LIB_STATUS_OK) {
            nxvm_machine_runtime_runner_fail(session);
            continue;
        }
        if (result.reason == X86_CORE_BASE_MACHINE_STOP_RESET_REQUESTED) {
            /* Core reset the requested processor state before returning. */
            nxvm_machine_runtime_debug_reset(&session->debug);
        }
        if (result.reason == X86_CORE_BASE_MACHINE_STOP_REQUESTED) {
            nxvm_machine_runtime_control_stop(control);
        }
        if (result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT) {
            /* Architectural shutdown is a resident CPU state, not a normal
             * HLT wait and not a Core fault.  End this host run without
             * requesting product stop, so only CPU reset, a qualified NMI,
             * or an explicit board reset can release the chip state. */
            if (result.detail == X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN) {
                nxvm_machine_runtime_control_end_run(control);
                continue;
            }
            lib_bool advanced = LIB_FALSE;
            lib_status time_status = nxvm_machine_runtime_waiting_advance(
                session, &result, &advanced);

            if (time_status != LIB_STATUS_OK) nxvm_machine_runtime_runner_fail(session);
            else if (!advanced) {
                /* Core has no source-qualified deadline to advance.  Yielding
                 * gives host input/control a turn without manufacturing guest
                 * time or restoring the old fixed-delay polling loop. */
                lib_base_sync_yield();
            }
        }
    }
}
