#include "session_checks_interface.h"
#include "x86-nxvm/machine/machine_private.h"

test_board_plan_observation test_x86_nxvm_session_capture_plan(const x86_nxvm_machine *session)
{
    return test_board_capture_plan(session->x86_nxvm_board_plan);
}

lib_bool test_x86_nxvm_session_has_plan(const x86_nxvm_machine *session)
{
    return session->x86_nxvm_board_plan != LIB_NULL;
}

lib_bool test_x86_nxvm_session_plan_matches(const x86_nxvm_machine *session,
    const x86_nxvm_board_config *expected,
    const x86_nxvm_board_controller_timing_rules *controller_timing)
{
    return test_board_plan_timing_matches(session->x86_nxvm_board_plan,
        expected, controller_timing);
}
