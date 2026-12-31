#include "lib/types/scalar_interface.h"
#include "lib/types/file_interface.h"

#include "test/ibmpc-machine/backend/setup/session_ini_interface.h"

static lib_status ibmpc_machine_test_backend_integration_session_ini_reject_transform(ibmpc_machine_test_backend_setup_ini_session *session,
    void *opaque)
{
    (void)session;
    (void)opaque;
    return LIB_STATUS_UNSUPPORTED;
}

int main(int argc, char **argv)
{
    ibmpc_machine_test_backend_setup_ini_session session = {0};

    if (ibmpc_machine_test_backend_setup_ini_session_restart(&session) != LIB_STATUS_INVALID_ARGUMENT ||
        session.session != LIB_NULL || session.emulator_machine != LIB_NULL)
        return 1;
    if (argc != 3 || ibmpc_machine_test_backend_setup_ini_session_open_with_overlay_transform(argv[1],
            argv[2], ibmpc_machine_test_backend_integration_session_ini_reject_transform, LIB_NULL, &session) !=
            LIB_STATUS_UNSUPPORTED || session.session != LIB_NULL ||
        session.emulator_machine != LIB_NULL)
        return 2;
    ibmpc_machine_test_backend_setup_ini_session_close(&session);
    lib_c_printf("CORE:SESSION-INI-STATUS:OK\n");
    return 0;
}
