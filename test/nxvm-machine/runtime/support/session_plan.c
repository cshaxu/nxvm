#include "session_checks_interface.h"
#include "nxvm-machine/runtime/machine_private.h"

test_board_plan_observation test_nxvm_session_capture_plan(const nxvm_machine *session)
{
    return test_board_capture_plan(session->nxvm_board_plan);
}

lib_bool test_nxvm_session_has_plan(const nxvm_machine *session)
{
    return session->nxvm_board_plan != LIB_NULL;
}

lib_bool test_nxvm_session_plan_matches(const nxvm_machine *session,
    const nxvm_board_config *expected,
    const nxvm_board_controller_timing_rules *controller_timing)
{
    return test_board_plan_timing_matches(session->nxvm_board_plan,
        expected, controller_timing);
}
