#include "ibmpc-machine/runtime/machine_interface.h"
#include "lib/types/scalar_interface.h"
#include "lib/types/file_interface.h"

#include "x86-core-base/machine/machine_interface.h"
#include "ibmpc-machine/runtime/control.h"
#include "ibmpc-machine/runtime/machine_private.h"
#include "ibmpc-machine/runtime/waiting.h"
#include "session_cases_interface.h"

static lib_i32 ibmpc_machine_test_runtime_support_verify_ratio_compare(void)
{
    return ibmpc_machine_runtime_pacing_ratio_compare(1u, 2u, 2u, 3u) >= 0 ||
        ibmpc_machine_runtime_pacing_ratio_compare(2u, 3u, 1u, 2u) <= 0 ||
        ibmpc_machine_runtime_pacing_ratio_compare(7u, 11u, 14u, 22u) != 0 ||
        ibmpc_machine_runtime_pacing_ratio_compare(LIB_UINT64_MAX - 1u, LIB_UINT64_MAX,
            LIB_UINT64_MAX - 2u, LIB_UINT64_MAX - 1u) <= 0 ||
        ibmpc_machine_runtime_pacing_ratio_compare(LIB_UINT64_MAX - 2u, LIB_UINT64_MAX - 1u,
            LIB_UINT64_MAX - 1u, LIB_UINT64_MAX) >= 0;
}

static lib_i32 ibmpc_machine_test_runtime_support_verify_wait_speed(ibmpc_machine_runtime_instance *session, ibmpc_machine_runtime_speed speed)
{
    const x86_core_base_machine_run_result waiting = {
        .reason = X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT
    };
    lib_u64 before;
    lib_u64 after;
    x86_core_base_machine_time_observation observation;
    lib_bool advanced = LIB_FALSE;

    if (ibmpc_machine_runtime_set_speed(session, speed) != LIB_STATUS_OK ||
        x86_core_base_machine_get_elapsed_ticks(session->x86_core_base_machine_context, &before) != LIB_STATUS_OK) {
        return 1;
    }
    if (x86_core_base_machine_reset(session->x86_core_base_machine_context) != LIB_STATUS_OK ||
        x86_core_base_machine_bus_write(session->x86_core_base_machine_context, 0x0043u, 0x34u) !=
            LIB_STATUS_OK ||
        x86_core_base_machine_bus_write(session->x86_core_base_machine_context, 0x0040u, 4u) !=
            LIB_STATUS_OK ||
        x86_core_base_machine_bus_write(session->x86_core_base_machine_context, 0x0040u, 0u) !=
            LIB_STATUS_OK ||
        x86_core_base_machine_capture_time_observation(session->x86_core_base_machine_context, &observation) !=
            LIB_STATUS_OK || !observation.next_deadline_valid) return 1;
    if (x86_core_base_machine_get_elapsed_ticks(session->x86_core_base_machine_context, &before) != LIB_STATUS_OK) {
        return 1;
    }
    ibmpc_machine_runtime_executor_state_start(&session->control);
    if (ibmpc_machine_runtime_waiting_advance(session, &waiting, &advanced) != LIB_STATUS_OK ||
        !advanced || x86_core_base_machine_get_elapsed_ticks(session->x86_core_base_machine_context, &after) !=
            LIB_STATUS_OK || after <= before) {
        ibmpc_machine_runtime_executor_state_stop(&session->control);
        return 1;
    }
    if (ibmpc_machine_runtime_set_speed(session, IBMPC_MACHINE_RUNTIME_SPEED_STANDARD) != LIB_STATUS_INVALID_STATE) {
        ibmpc_machine_runtime_executor_state_stop(&session->control);
        return 1;
    }
    ibmpc_machine_runtime_executor_state_stop(&session->control);
    /* Stop may arrive after the runner's active check but before HLT service.
     * Cancellation must neither advance guest time nor become a fault. */
    before = after;
    advanced = 1;
    if (ibmpc_machine_runtime_waiting_advance(session, &waiting, &advanced) != LIB_STATUS_OK ||
        advanced || x86_core_base_machine_get_elapsed_ticks(session->x86_core_base_machine_context, &after) !=
            LIB_STATUS_OK || after != before) {
        lib_c_printf("Stopped HLT service must succeed without advancing time\n");
        return 1;
    }
    return 0;
}

lib_i32 ibmpc_machine_test_runtime_support_check_machine_speed_policy(ibmpc_machine_test_runtime_support_session_factory *create)
{
    ibmpc_machine_runtime_instance *default_session = LIB_NULL;
    ibmpc_machine_runtime_speed speed;
    lib_i32 failed = 0;

    if (create(LIB_NULL, &default_session) != LIB_STATUS_OK) {
        ibmpc_machine_runtime_destroy(default_session);
        return 1;
    }
    failed |= ibmpc_machine_runtime_get_speed(default_session, &speed) != LIB_STATUS_OK ||
        speed != IBMPC_MACHINE_RUNTIME_SPEED_STANDARD;
    failed |= ibmpc_machine_test_runtime_support_verify_ratio_compare();
    failed |= ibmpc_machine_test_runtime_support_verify_wait_speed(default_session, IBMPC_MACHINE_RUNTIME_SPEED_STANDARD);
    failed |= ibmpc_machine_test_runtime_support_verify_wait_speed(default_session, IBMPC_MACHINE_RUNTIME_SPEED_TURBO);
    failed |= ibmpc_machine_runtime_destroy(default_session) != LIB_STATUS_OK;
    if (failed) return 1;
    lib_c_printf("SESSION-SPEED-POLICY:OK\n");
    return 0;
}
