#include "nxvm-machine/runtime/machine_interface.h"
#include "lib/types/scalar_interface.h"
#include "lib/types/file_interface.h"

#include "nxvm-machine/runtime/control.h"
#include "nxvm-machine/runtime/lifecycle.h"
#include "nxvm-machine/runtime/machine_private.h"
#include "emulator_machine_fixture_interface.h"
#include "session_cases_interface.h"

static lib_bool wait_for(nxvm_machine *session,
    vm_test_emulator_machine_state_waiter *waiter, emulator_machine_state expected,
    const char *phase)
{
    if (vm_test_emulator_machine_wait_state(session, waiter, expected, 2000u))
        return LIB_TRUE;
    lib_c_printf("Lifecycle %s: expected=%d actual=%d\n", phase, (int)expected,
        session == LIB_NULL ? -1 : (int)emulator_machine_state_get(session->executor));
    return LIB_FALSE;
}

lib_i32 test_nxvm_check_console_pause_resume(test_nxvm_session_factory *create)
{
    nxvm_machine *session = LIB_NULL;
    vm_test_emulator_machine_state_waiter waiter = {0};
    lib_i32 failed = 0;

    if (create(LIB_NULL, &session) != LIB_STATUS_OK ||
        vm_test_emulator_machine_bind(session, &vm_test_publisher) != LIB_STATUS_OK ||
        vm_test_emulator_machine_state_waiter_initialize(session, &waiter) !=
            LIB_STATUS_OK ||
        nxvm_machine_resume(session) != LIB_STATUS_OK ||
        !wait_for(session, &waiter, EMULATOR_MACHINE_RUNNING, "start") ||
        nxvm_machine_request_pause(session) != LIB_STATUS_OK ||
        !wait_for(session, &waiter, EMULATOR_MACHINE_PAUSED, "pause") ||
        emulator_machine_state_get(session->executor) != EMULATOR_MACHINE_PAUSED ||
        nxvm_machine_resume(session) != LIB_STATUS_OK ||
        !wait_for(session, &waiter, EMULATOR_MACHINE_RUNNING, "resume")) failed = 1;
    nxvm_machine_stop(session);
    failed |= !wait_for(session, &waiter, EMULATOR_MACHINE_STOPPED, "stop");
    vm_test_emulator_machine_unbind(session, &vm_test_publisher);
    vm_test_emulator_machine_state_waiter_finalize(&waiter);
    failed |= nxvm_machine_destroy(session) != LIB_STATUS_OK;
    if (failed) return 1;
    lib_c_printf("COMPOSITION-PAUSE-RESUME:OK\n");
    return 0;
}
