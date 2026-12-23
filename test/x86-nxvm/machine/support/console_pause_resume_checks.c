#include "x86-nxvm/machine/machine_interface.h"
#include "lib/types/scalar_interface.h"
#include "lib/types/file_interface.h"

#include "x86-nxvm/machine/control.h"
#include "x86-nxvm/machine/lifecycle.h"
#include "x86-nxvm/machine/machine_private.h"
#include "emulator_machine_fixture_interface.h"
#include "session_cases_interface.h"

static lib_bool wait_for(x86_nxvm_machine *session,
    vm_test_emulator_machine_state_waiter *waiter, emulator_machine_state expected,
    const char *phase)
{
    if (vm_test_emulator_machine_wait_state(session, waiter, expected, 2000u))
        return LIB_TRUE;
    lib_c_printf("Lifecycle %s: expected=%d actual=%d\n", phase, (int)expected,
        session == LIB_NULL ? -1 : (int)emulator_machine_state_get(session->executor));
    return LIB_FALSE;
}

lib_i32 test_x86_nxvm_check_console_pause_resume(test_x86_nxvm_session_factory *create)
{
    x86_nxvm_machine *session = LIB_NULL;
    vm_test_emulator_machine_state_waiter waiter = {0};
    lib_i32 failed = 0;

    if (create(LIB_NULL, &session) != LIB_STATUS_OK ||
        vm_test_emulator_machine_bind(session, &vm_test_publisher) != LIB_STATUS_OK ||
        vm_test_emulator_machine_state_waiter_initialize(session, &waiter) !=
            LIB_STATUS_OK ||
        x86_nxvm_machine_resume(session) != LIB_STATUS_OK ||
        !wait_for(session, &waiter, EMULATOR_MACHINE_RUNNING, "start") ||
        x86_nxvm_machine_request_pause(session) != LIB_STATUS_OK ||
        !wait_for(session, &waiter, EMULATOR_MACHINE_PAUSED, "pause") ||
        emulator_machine_state_get(session->executor) != EMULATOR_MACHINE_PAUSED ||
        x86_nxvm_machine_resume(session) != LIB_STATUS_OK ||
        !wait_for(session, &waiter, EMULATOR_MACHINE_RUNNING, "resume")) failed = 1;
    x86_nxvm_machine_stop(session);
    failed |= !wait_for(session, &waiter, EMULATOR_MACHINE_STOPPED, "stop");
    vm_test_emulator_machine_unbind(session, &vm_test_publisher);
    vm_test_emulator_machine_state_waiter_finalize(&waiter);
    failed |= x86_nxvm_machine_destroy(session) != LIB_STATUS_OK;
    if (failed) return 1;
    lib_c_printf("COMPOSITION-PAUSE-RESUME:OK\n");
    return 0;
}
