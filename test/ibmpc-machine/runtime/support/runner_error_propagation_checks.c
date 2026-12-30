#include "ibmpc-machine/runtime/machine_interface.h"
#include "lib/types/scalar_interface.h"
#include "lib/types/file_interface.h"

#include "ibmpc-machine/runtime/lifecycle.h"
#include "ibmpc-machine/runtime/machine_private.h"
#include "emulator_machine_fixture_interface.h"
#include "runner_failure_fixture.h"
#include "session_cases_interface.h"

static lib_i32 ibmpc_machine_test_runtime_support_runner_error_wait(const ibmpc_machine_runtime_instance *machine,
    const ibmpc_machine_test_runtime_support_emulator_machine_state_waiter *waiter)
{
    return ibmpc_machine_test_runtime_support_emulator_machine_wait_state(machine, waiter,
        EMULATOR_MACHINE_ERROR, 2000u);
}

static lib_i32 ibmpc_machine_test_runtime_support_runner_reset_failure_reports_error(ibmpc_machine_test_runtime_support_session_factory *create)
{
    ibmpc_machine_runtime_instance *machine = LIB_NULL;
    ibmpc_machine_test_runtime_support_emulator_machine_state_waiter waiter = {0};
    kvm_base_publisher publisher;
    lib_i32 succeeded = 0;

    if (create(LIB_NULL, &machine) !=
            LIB_STATUS_OK || machine == LIB_NULL ||
        ibmpc_machine_test_runtime_support_emulator_machine_bind(machine, &publisher) != LIB_STATUS_OK ||
        ibmpc_machine_test_runtime_support_emulator_machine_state_waiter_initialize(machine, &waiter) !=
            LIB_STATUS_OK ||
        ibmpc_machine_runtime_resume(machine) != LIB_STATUS_OK) goto done;
    if (!ibmpc_machine_test_runtime_support_emulator_machine_wait_state(machine, &waiter,
            EMULATOR_MACHINE_RUNNING, 2000u)) goto done;
    if (ibmpc_machine_runtime_request_pause(machine) != LIB_STATUS_OK ||
        !ibmpc_machine_test_runtime_support_emulator_machine_wait_state(machine, &waiter,
            EMULATOR_MACHINE_PAUSED, 2000u)) goto done;
    /* The adapter receives an existing reset failure, not a rewritten Core. */
    if (ibmpc_machine_test_runtime_support_runner_reject_reset(machine) != LIB_STATUS_OK ||
        ibmpc_machine_runtime_resume(machine) != LIB_STATUS_OK ||
        !ibmpc_machine_test_runtime_support_emulator_machine_wait_state(machine, &waiter,
            EMULATOR_MACHINE_RUNNING, 2000u)) goto done;
    if (ibmpc_machine_runtime_control_reset(machine) != LIB_STATUS_OK ||
        !ibmpc_machine_test_runtime_support_runner_error_wait(machine, &waiter)) goto done;
    succeeded = machine->runner_failed == LIB_TRUE && !ibmpc_machine_test_runtime_support_runner_failure_pending();

done:
    if (machine != LIB_NULL) {
        ibmpc_machine_test_runtime_support_emulator_machine_unbind(machine, &publisher);
        succeeded = ibmpc_machine_test_runtime_support_runner_reject_reset(LIB_NULL) == LIB_STATUS_OK && succeeded;
        succeeded = ibmpc_machine_runtime_destroy(machine) == LIB_STATUS_OK && succeeded;
    }
    ibmpc_machine_test_runtime_support_emulator_machine_state_waiter_finalize(&waiter);
    return succeeded;
}

lib_i32 ibmpc_machine_test_runtime_support_check_runner_error_propagation(ibmpc_machine_test_runtime_support_session_factory *create)
{
    ibmpc_machine_runtime_instance *machine = LIB_NULL;
    ibmpc_machine_test_runtime_support_emulator_machine_state_waiter waiter = {0};
    kvm_base_publisher publisher;
    lib_i32 succeeded = 0;

    if (create(LIB_NULL, &machine) !=
            LIB_STATUS_OK || machine == LIB_NULL ||
        ibmpc_machine_test_runtime_support_emulator_machine_bind(machine, &publisher) != LIB_STATUS_OK ||
        ibmpc_machine_test_runtime_support_emulator_machine_state_waiter_initialize(machine, &waiter) !=
            LIB_STATUS_OK ||
        ibmpc_machine_runtime_resume(machine) != LIB_STATUS_OK) goto done;
    if (!ibmpc_machine_test_runtime_support_emulator_machine_wait_state(machine, &waiter,
            EMULATOR_MACHINE_RUNNING, 2000u) ||
        ibmpc_machine_runtime_request_pause(machine) != LIB_STATUS_OK) goto done;
    if (!ibmpc_machine_test_runtime_support_emulator_machine_wait_state(machine, &waiter,
            EMULATOR_MACHINE_PAUSED, 2000u)) goto done;
    /* Rejection leaves stale fault data in the output and must not publish it. */
    if (ibmpc_machine_test_runtime_support_runner_reject_run(machine) != LIB_STATUS_OK ||
        ibmpc_machine_runtime_resume(machine) != LIB_STATUS_OK ||
        !ibmpc_machine_test_runtime_support_runner_error_wait(machine, &waiter))
        goto done;
    succeeded = machine->runner_failed == LIB_TRUE && !ibmpc_machine_test_runtime_support_runner_failure_pending() &&
        !machine->fault_outcome.valid && ibmpc_machine_test_runtime_support_runner_reset_failure_reports_error(create);

done:
    if (machine != LIB_NULL) {
        ibmpc_machine_test_runtime_support_emulator_machine_unbind(machine, &publisher);
        succeeded = ibmpc_machine_test_runtime_support_runner_reject_run(LIB_NULL) == LIB_STATUS_OK && succeeded;
        succeeded = ibmpc_machine_runtime_destroy(machine) == LIB_STATUS_OK && succeeded;
    }
    ibmpc_machine_test_runtime_support_emulator_machine_state_waiter_finalize(&waiter);
    if (!succeeded) return 1;
    lib_c_printf("RUNNER-ERROR-PROPAGATION:OK\n");
    return 0;
}
