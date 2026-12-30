#include "ibmpc-machine/runtime/machine_interface.h"
#include "lib/types/scalar_interface.h"
#include "lib/types/file_interface.h"

#include "ibmpc-machine/runtime/control.h"
#include "ibmpc-machine/runtime/lifecycle.h"
#include "ibmpc-machine/runtime/machine_private.h"
#include "emulator_machine_fixture_interface.h"
#include "session_cases_interface.h"

static lib_bool ibmpc_machine_test_runtime_support_wait_for(ibmpc_machine_runtime_instance *session,
    ibmpc_machine_test_runtime_support_emulator_machine_state_waiter *waiter, emulator_machine_state expected,
    const char *phase)
{
    if (ibmpc_machine_test_runtime_support_emulator_machine_wait_state(session, waiter, expected, 2000u))
        return LIB_TRUE;
    lib_c_printf("Lifecycle %s: expected=%d actual=%d\n", phase, (int)expected,
        session == LIB_NULL ? -1 : (int)emulator_machine_state_get(session->executor));
    return LIB_FALSE;
}

lib_i32 ibmpc_machine_test_runtime_support_check_console_pause_resume(ibmpc_machine_test_runtime_support_session_factory *create)
{
    ibmpc_machine_runtime_instance *session = LIB_NULL;
    ibmpc_machine_test_runtime_support_emulator_machine_state_waiter waiter = {0};
    lib_i32 failed = 0;

    if (create(LIB_NULL, &session) != LIB_STATUS_OK ||
        ibmpc_machine_test_runtime_support_emulator_machine_bind(session, &ibmpc_machine_test_runtime_support_publisher) != LIB_STATUS_OK ||
        ibmpc_machine_test_runtime_support_emulator_machine_state_waiter_initialize(session, &waiter) !=
            LIB_STATUS_OK ||
        ibmpc_machine_runtime_resume(session) != LIB_STATUS_OK ||
        !ibmpc_machine_test_runtime_support_wait_for(session, &waiter, EMULATOR_MACHINE_RUNNING, "start") ||
        ibmpc_machine_runtime_request_pause(session) != LIB_STATUS_OK ||
        !ibmpc_machine_test_runtime_support_wait_for(session, &waiter, EMULATOR_MACHINE_PAUSED, "pause") ||
        emulator_machine_state_get(session->executor) != EMULATOR_MACHINE_PAUSED ||
        ibmpc_machine_runtime_resume(session) != LIB_STATUS_OK ||
        !ibmpc_machine_test_runtime_support_wait_for(session, &waiter, EMULATOR_MACHINE_RUNNING, "resume")) failed = 1;
    ibmpc_machine_runtime_stop(session);
    failed |= !ibmpc_machine_test_runtime_support_wait_for(session, &waiter, EMULATOR_MACHINE_STOPPED, "stop");
    ibmpc_machine_test_runtime_support_emulator_machine_unbind(session, &ibmpc_machine_test_runtime_support_publisher);
    ibmpc_machine_test_runtime_support_emulator_machine_state_waiter_finalize(&waiter);
    failed |= ibmpc_machine_runtime_destroy(session) != LIB_STATUS_OK;
    if (failed) return 1;
    lib_c_printf("COMPOSITION-PAUSE-RESUME:OK\n");
    return 0;
}
