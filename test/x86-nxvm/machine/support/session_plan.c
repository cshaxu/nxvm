#include "session_checks.h"
#include "x86-nxvm/machine/machine_private.h"

test_board_plan_observation test_x86_nxvm_session_capture_plan(const x86_nxvm_machine *session)
{
    return test_board_capture_plan(session->x86_nxvm_board_plan);
}
