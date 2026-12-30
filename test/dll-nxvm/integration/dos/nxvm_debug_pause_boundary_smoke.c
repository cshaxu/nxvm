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
    lib_status status;

    if (session == LIB_NULL || session->emulator_machine == LIB_NULL ||
        emulator_machine_debug_acquire(session->emulator_machine, &lease) != LIB_STATUS_OK ||
        emulator_machine_debug_execute_with_lease(session->emulator_machine, &lease,
            &request, sizeof(request), &response, sizeof(response),
            &response_size) != LIB_STATUS_OK || response_size != sizeof(response) ||
        ibmpc_machine_test_backend_setup_ini_session_resume_until_paused(session, 2000u) != LIB_STATUS_OK ||
        emulator_machine_debug_acquire(session->emulator_machine, &lease) != LIB_STATUS_OK) {
        printf("trace-one setup failed: response-size=%u state=%u\n",
            (unsigned)response_size, session == LIB_NULL ||
            session->emulator_machine == LIB_NULL ? 0u :
            (unsigned)emulator_machine_state_get(session->emulator_machine));
        return 0;
    }
    request.operation = X86_DEBUG_GET_EXECUTION_RESULT;
    request.execution_kind = X86_DEBUG_EXECUTION_NONE;
    request.instruction_count = 0u;
    response_size = 0u;
    status = emulator_machine_debug_execute_with_lease(
        session->emulator_machine, &lease, &request, sizeof(request),
        &response, sizeof(response), &response_size);
    if (status != LIB_STATUS_OK || response_size != sizeof(response) ||
        !response.enabled || response.value != 1u) {
        printf("trace-one result failed: status=%u response-size=%u\n",
            (unsigned)status, (unsigned)response_size);
        return 0;
    }
    return 1;
}

lib_i32 main(lib_i32 argc, char **argv)
{
    ibmpc_machine_test_backend_setup_ini_session ini_session;
    const char *stage = "start";
    lib_status status;
    if (argc != 3 || ibmpc_machine_test_backend_setup_ini_session_open(argv[1], argv[2],
            &ini_session) != LIB_STATUS_OK) return 77;
    status = ibmpc_machine_test_backend_setup_ini_session_start(&ini_session);
    if (status != LIB_STATUS_OK) goto fail;
    stage = "pause";
    status = ibmpc_machine_test_backend_setup_ini_session_pause(&ini_session, 2000u);
    if (status != LIB_STATUS_OK) goto fail;
    stage = "reset";
    status = ibmpc_machine_test_backend_setup_ini_session_reset(&ini_session, 2000u);
    if (status != LIB_STATUS_OK) goto fail;
    stage = "trace-one";
    if (!dll_nxvm_test_integration_dos_debug_trace_one(&ini_session)) goto fail;
    stage = "resume";
    status = ibmpc_machine_test_backend_setup_ini_session_resume(&ini_session, 2000u);
    if (status != LIB_STATUS_OK) goto fail;
    stage = "wait-running";
    if (!ibmpc_machine_test_backend_setup_ini_session_wait_for_state(&ini_session,
            EMULATOR_MACHINE_RUNNING, 2000u)) goto fail;
    stage = "pause-after-resume";
    status = ibmpc_machine_test_backend_setup_ini_session_pause(&ini_session, 2000u);
    if (status != LIB_STATUS_OK) goto fail;
    ibmpc_machine_test_backend_setup_ini_session_close(&ini_session);
    puts("NXVM:PAUSE-BOUNDARY:OK");
    return 0;

fail:
    printf("pause-boundary failed: stage=%s status=%u state=%u\n", stage,
        (unsigned)status, ini_session.emulator_machine == LIB_NULL ? 0u :
        (unsigned)emulator_machine_state_get(ini_session.emulator_machine));
    ibmpc_machine_test_backend_setup_ini_session_close(&ini_session);
    return 1;
}
