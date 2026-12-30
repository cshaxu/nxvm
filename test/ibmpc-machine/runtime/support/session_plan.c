#include "session_checks_interface.h"
#include "ibmpc-machine/runtime/machine_private.h"

ibmpc_hardware_test_board_base_support_plan_observation ibmpc_machine_test_runtime_support_session_capture_plan(const ibmpc_machine_runtime_instance *session)
{
    return ibmpc_hardware_test_board_base_support_capture_plan(session->board_plan);
}

lib_bool ibmpc_machine_test_runtime_support_session_has_plan(const ibmpc_machine_runtime_instance *session)
{
    return session->board_plan != LIB_NULL;
}

lib_bool ibmpc_machine_test_runtime_support_session_plan_matches(const ibmpc_machine_runtime_instance *session,
    const ibmpc_hardware_board_base_config *expected,
    const ibmpc_hardware_board_base_controller_timing_rules *controller_timing)
{
    return ibmpc_hardware_test_board_base_support_plan_timing_matches(session->board_plan,
        expected, controller_timing);
}
