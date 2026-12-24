#ifndef TEST_NXVM_SESSION_CASES_H
#define TEST_NXVM_SESSION_CASES_H

#include "nxvm-machine/runtime/machine_interface.h"

typedef lib_status test_nxvm_session_factory(const nxvm_machine_config *requested,
    nxvm_machine **out_session);

lib_i32 test_nxvm_check_display_composition(test_nxvm_session_factory *create);
lib_i32 test_nxvm_check_machine_speed_policy(test_nxvm_session_factory *create);
lib_i32 test_nxvm_check_x86_debug_mapping(test_nxvm_session_factory *create);
lib_i32 test_nxvm_check_console_pause_resume(test_nxvm_session_factory *create);
lib_i32 test_nxvm_check_runner_display_cadence(test_nxvm_session_factory *create);
lib_i32 test_nxvm_check_runner_error_propagation(test_nxvm_session_factory *create);
lib_i32 test_nxvm_check_fault_outcome_runner(test_nxvm_session_factory *create);

#endif
