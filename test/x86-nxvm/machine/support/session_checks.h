#ifndef TEST_X86_NXVM_MACHINE_SESSION_CHECKS_H
#define TEST_X86_NXVM_MACHINE_SESSION_CHECKS_H

#include "x86-nxvm/machine/machine_interface.h"
#include "x86-nxvm/board-base/machine_board_interface.h"
#include "../../board-base/support/composition_fixture.h"

/* Borrow from a live, stopped test session only. Do not retain across
 * reset, reconfiguration or destroy, and never share with a worker. */
typedef struct test_x86_nxvm_session_view {
    x86_core_machine *core;
    x86_nxvm_board_state *board;
    const x86_nxvm_machine_construction *construction;
} test_x86_nxvm_session_view;

test_x86_nxvm_session_view test_x86_nxvm_session_observe(const x86_nxvm_machine *session);
lib_bool test_x86_nxvm_session_reset(x86_nxvm_machine *session);
lib_bool test_x86_nxvm_session_fdd_matches(const x86_nxvm_machine *session,
    lib_u32 cylinders, lib_u32 heads, lib_u32 sectors);
test_board_plan_observation test_x86_nxvm_session_capture_plan(const x86_nxvm_machine *session);

#endif
