#ifndef IBMPC_MACHINE_TEST_RUNTIME_SUPPORT_RUNNER_FAILURE_FIXTURE_H
#define IBMPC_MACHINE_TEST_RUNTIME_SUPPORT_RUNNER_FAILURE_FIXTURE_H
#include "ibmpc-machine/runtime/machine_interface.h"

/* Arm only at the paused boundary; passing null clears the one-shot failure. */
lib_status ibmpc_machine_test_runtime_support_runner_reject_run(const ibmpc_machine_runtime_instance *machine);
lib_status ibmpc_machine_test_runtime_support_runner_reject_reset(const ibmpc_machine_runtime_instance *machine);
lib_bool ibmpc_machine_test_runtime_support_runner_failure_pending(void);
#endif
