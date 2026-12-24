#ifndef NXVM_MACHINE_TEST_RUNTIME_SUPPORT_RUNNER_FAILURE_FIXTURE_H
#define NXVM_MACHINE_TEST_RUNTIME_SUPPORT_RUNNER_FAILURE_FIXTURE_H
#include "nxvm-machine/runtime/machine_interface.h"

/* Arm only at the paused boundary; passing null clears the one-shot failure. */
lib_status nxvm_machine_test_runtime_support_runner_reject_run(const nxvm_machine_runtime_instance *machine);
lib_status nxvm_machine_test_runtime_support_runner_reject_reset(const nxvm_machine_runtime_instance *machine);
lib_bool nxvm_machine_test_runtime_support_runner_failure_pending(void);
#endif
