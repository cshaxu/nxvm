#include "session_checks_interface.h"
#include "nxvm-machine/runtime/machine_private.h"

test_board_plan_observation nxvm_machine_test_runtime_support_session_capture_plan(const nxvm_machine_runtime_instance *session)
{
    return test_board_capture_plan(session->board_plan);
}

lib_bool nxvm_machine_test_runtime_support_session_has_plan(const nxvm_machine_runtime_instance *session)
{
    return session->board_plan != LIB_NULL;
}

lib_bool nxvm_machine_test_runtime_support_session_plan_matches(const nxvm_machine_runtime_instance *session,
    const nxvm_hardware_board_base_config *expected,
    const nxvm_hardware_board_base_controller_timing_rules *controller_timing)
{
    return test_board_plan_timing_matches(session->board_plan,
        expected, controller_timing);
}
