#include "lib/types/scalar_interface.h"

#include "lib/base/sync_interface.h"
#include "lib/base/clock_interface.h"
#include "ibmpc-machine/runtime/control.h"
#include "ibmpc-machine/runtime/machine_private.h"
#include "ibmpc-machine/runtime/waiting.h"

/* Compare positive rational values without cross multiplication overflow. */
lib_i32 ibmpc_machine_runtime_pacing_ratio_compare(lib_u64 left_numerator,
    lib_u64 left_denominator, lib_u64 right_numerator,
    lib_u64 right_denominator)
{
    lib_bool inverted = LIB_FALSE;

    if (left_denominator == 0u || right_denominator == 0u) return 0;
    for (;;) {
        lib_u64 left_integer = left_numerator / left_denominator;
        lib_u64 right_integer = right_numerator / right_denominator;
        lib_u64 left_remainder;
        lib_u64 right_remainder;
        lib_i32 result;

        if (left_integer != right_integer) {
            result = left_integer < right_integer ? -1 : 1;
            return inverted ? -result : result;
        }
        left_remainder = left_numerator % left_denominator;
        right_remainder = right_numerator % right_denominator;
        if (left_remainder == 0u || right_remainder == 0u) {
            if (left_remainder == right_remainder) return 0;
            result = left_remainder == 0u ? -1 : 1;
            return inverted ? -result : result;
        }
        left_numerator = left_denominator;
        left_denominator = left_remainder;
        right_numerator = right_denominator;
        right_denominator = right_remainder;
        inverted = !inverted;
    }
}

void ibmpc_machine_runtime_pacing_reset(ibmpc_machine_runtime_instance *session)
{
    if (session == LIB_NULL) return;
    session->pacing_origin_valid = LIB_FALSE;
    session->pacing_host_origin_units = 0u;
    session->pacing_host_units_per_second = 0u;
    session->pacing_core_origin_ticks = 0u;
}

static lib_bool ibmpc_machine_runtime_pacing_waits_at_least_millisecond(
    const ibmpc_machine_runtime_instance *session, const x86_core_base_machine_time_observation *observation,
    lib_u64 target_tick, lib_u64 host_units)
{
    lib_u64 host_lead;

    if (session == LIB_NULL || observation == LIB_NULL ||
        session->pacing_host_units_per_second < 1000u) return LIB_FALSE;
    host_lead = session->pacing_host_units_per_second / 1000u;
    if (host_units > LIB_UINT64_MAX - host_lead) return LIB_FALSE;
    return ibmpc_machine_runtime_pacing_ratio_compare(target_tick -
            session->pacing_core_origin_ticks,
            observation->pacing_ticks_per_second, host_units -
            session->pacing_host_origin_units + host_lead,
            session->pacing_host_units_per_second) > 0;
}

static lib_bool ibmpc_machine_runtime_pacing_target_due(ibmpc_machine_runtime_instance *session,
    const x86_core_base_machine_time_observation *observation,
    lib_u64 target_tick)
{
    lib_u64 host_units;
    lib_u64 host_units_per_second;

    if (session == LIB_NULL || observation == LIB_NULL ||
        !observation->pacing_time_available ||
        observation->pacing_ticks_per_second == 0u ||
        session->speed != IBMPC_MACHINE_RUNTIME_SPEED_STANDARD) return LIB_TRUE;
    if (lib_base_clock_monotonic_counter(&host_units,
            &host_units_per_second) != LIB_STATUS_OK || host_units_per_second == 0u) {
        ibmpc_machine_runtime_pacing_reset(session);
        return LIB_TRUE;
    }
    if (!session->pacing_origin_valid ||
        session->pacing_host_units_per_second != host_units_per_second ||
        host_units < session->pacing_host_origin_units ||
        target_tick < session->pacing_core_origin_ticks) {
        session->pacing_host_origin_units = host_units;
        session->pacing_host_units_per_second = host_units_per_second;
        session->pacing_core_origin_ticks = observation->elapsed_ticks;
        session->pacing_origin_valid = LIB_TRUE;
    }
    while (ibmpc_machine_runtime_pacing_ratio_compare(target_tick -
            session->pacing_core_origin_ticks,
            observation->pacing_ticks_per_second, host_units -
            session->pacing_host_origin_units,
            session->pacing_host_units_per_second) > 0) {
        if (!ibmpc_machine_runtime_executor_state_is_active(&session->control)) return LIB_FALSE;
        /* Keep the final sub-millisecond interval responsive without a
         * fixed 1 ms oversleep. Neither branch advances guest time. */
        if (ibmpc_machine_runtime_pacing_waits_at_least_millisecond(session, observation,
                target_tick, host_units)) {
            lib_base_sync_sleep_milliseconds(1u);
        } else {
            lib_base_sync_yield();
        }
        if (lib_base_clock_monotonic_counter(&host_units,
                &host_units_per_second) != LIB_STATUS_OK ||
            host_units_per_second != session->pacing_host_units_per_second ||
            host_units < session->pacing_host_origin_units) {
            ibmpc_machine_runtime_pacing_reset(session);
            return LIB_TRUE;
        }
    }
    return LIB_TRUE;
}

lib_status ibmpc_machine_runtime_pacing_wait(ibmpc_machine_runtime_instance *session)
{
    x86_core_base_machine_time_observation observation;

    if (session == LIB_NULL || session->x86_core_base_machine_context == LIB_NULL) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    if (session->speed != IBMPC_MACHINE_RUNTIME_SPEED_STANDARD ||
        x86_core_base_machine_capture_time_observation(session->x86_core_base_machine_context,
            &observation) != LIB_STATUS_OK || !observation.pacing_time_available)
        return LIB_STATUS_OK;
    (void)ibmpc_machine_runtime_pacing_target_due(session, &observation,
        observation.elapsed_ticks);
    return LIB_STATUS_OK;
}

lib_status ibmpc_machine_runtime_waiting_advance(ibmpc_machine_runtime_instance *session,
    const x86_core_base_machine_run_result *result, lib_bool *out_advanced)
{
    x86_core_base_machine_time_observation observation;
    lib_u8 advanced;
    lib_status status;

    if (session == LIB_NULL || result == LIB_NULL || out_advanced == LIB_NULL ||
        session->x86_core_base_machine_context == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_advanced = LIB_FALSE;
    if (result->reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT) {
        return LIB_STATUS_INVALID_STATE;
    }
    /* Stop can arrive after the runner's active check. It cancels remaining
     * HLT service; it is not a failed guest operation. */
    if (!ibmpc_machine_runtime_executor_state_is_active(&session->control)) return LIB_STATUS_OK;
    status = x86_core_base_machine_capture_time_observation(session->x86_core_base_machine_context,
        &observation);
    if (status != LIB_STATUS_OK) return status;
    if (!observation.next_deadline_valid) {
        if (observation.progress_disposition !=
                X86_CORE_BASE_MACHINE_TIME_PROGRESS_L1_COMPATIBILITY) {
            return LIB_STATUS_OK;
        }
        /* Standard may pace only completed Core progress.  This does not
         * request a guest duration; the following bounded quantum is wholly
         * selected and advanced by Core. */
        if (session->speed == IBMPC_MACHINE_RUNTIME_SPEED_STANDARD &&
            !ibmpc_machine_runtime_pacing_target_due(session, &observation,
                observation.elapsed_ticks)) return LIB_STATUS_OK;
        status = x86_core_base_machine_advance_l1_compatibility(session->x86_core_base_machine_context, &advanced);
        if (status == LIB_STATUS_OK && advanced) *out_advanced = LIB_TRUE;
        return status;
    }
    if (session->speed == IBMPC_MACHINE_RUNTIME_SPEED_STANDARD &&
        !ibmpc_machine_runtime_pacing_target_due(session, &observation,
            observation.next_deadline_tick)) {
        return LIB_STATUS_OK;
    }
    status = x86_core_base_machine_advance_to_next_deadline(session->x86_core_base_machine_context, &advanced);
    if (status == LIB_STATUS_OK && advanced) *out_advanced = LIB_TRUE;
    return status;
}
