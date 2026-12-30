#include "x86-debug/product/protocol_interface.h"
#include "ibmpc-machine/runtime/machine_interface.h"
#include "lib/types/scalar_interface.h"
#include <stdio.h>
#include "test/ibmpc-machine/backend/setup/session_ini_interface.h"

static lib_i32 dll_nxvm_test_integration_dos_debug_trace_one(ibmpc_machine_test_backend_setup_ini_session *session)
{
    emulator_machine_debug_lease lease;
    x86_debug_request request = {
        .operation = X86_DEBUG_SET_EXECUTION_PLAN,
        .execution_kind = X86_DEBUG_EXECUTION_TRACE,
        .instruction_count = 1u
    };
    x86_debug_response response;
    lib_size response_size = 0u;

    if (session == LIB_NULL || session->emulator_machine == LIB_NULL ||
        emulator_machine_debug_acquire(session->emulator_machine, &lease) != LIB_STATUS_OK ||
        emulator_machine_debug_execute_with_lease(session->emulator_machine, &lease,
            &request, sizeof(request), &response, sizeof(response),
            &response_size) != LIB_STATUS_OK || response_size != sizeof(response) ||
        ibmpc_machine_test_backend_setup_ini_session_resume_until_paused(session, 2000u) != LIB_STATUS_OK ||
        emulator_machine_debug_acquire(session->emulator_machine, &lease) != LIB_STATUS_OK) {
        return 0;
    }
    request.operation = X86_DEBUG_GET_EXECUTION_RESULT;
    request.execution_kind = X86_DEBUG_EXECUTION_NONE;
    request.instruction_count = 0u;
    response_size = 0u;
    return emulator_machine_debug_execute_with_lease(session->emulator_machine, &lease,
        &request, sizeof(request), &response, sizeof(response), &response_size) ==
        LIB_STATUS_OK && response_size == sizeof(response) && response.enabled &&
        response.value == 1u;
}

lib_i32 main(lib_i32 argc, char **argv)
{
    ibmpc_machine_test_backend_setup_ini_session ini_session;

    if (argc != 3 || ibmpc_machine_test_backend_setup_ini_session_open(argv[1], argv[2],
            &ini_session) != LIB_STATUS_OK) return 77;
    if (ibmpc_machine_test_backend_setup_ini_session_start(&ini_session) != LIB_STATUS_OK ||
        ibmpc_machine_test_backend_setup_ini_session_pause(&ini_session, 2000u) != LIB_STATUS_OK ||
        ibmpc_machine_test_backend_setup_ini_session_reset(&ini_session, 2000u) != LIB_STATUS_OK ||
        !dll_nxvm_test_integration_dos_debug_trace_one(&ini_session) ||
        ibmpc_machine_test_backend_setup_ini_session_resume(&ini_session, 2000u) != LIB_STATUS_OK ||
        ibmpc_machine_test_backend_setup_ini_session_wait_for_state(&ini_session,
            EMULATOR_MACHINE_RUNNING, 2000u) == 0 ||
        ibmpc_machine_test_backend_setup_ini_session_pause(&ini_session, 2000u) != LIB_STATUS_OK) goto fail;
    ibmpc_machine_test_backend_setup_ini_session_close(&ini_session);
    puts("NXVM:UNIFIED-DEBUG-BACKEND:OK");
    return 0;

fail:
    ibmpc_machine_test_backend_setup_ini_session_close(&ini_session);
    return 1;
}
