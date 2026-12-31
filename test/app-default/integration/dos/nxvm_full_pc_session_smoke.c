#include "lib/types/scalar_interface.h"
#include <stdio.h>

#include "x86-core-base/machine/machine_interface.h"
#include "test/ibmpc-machine/backend/setup/session_ini_interface.h"

lib_i32 main(lib_i32 argc, char **argv)
{
    ibmpc_machine_test_backend_setup_ini_session ini_session;
    ibmpc_machine_runtime_reset_vector vector;
    ibmpc_machine_runtime_instance *session;

    if (argc != 3 || ibmpc_machine_test_backend_setup_ini_session_open(argv[1], argv[2],
            &ini_session) != LIB_STATUS_OK) return 77;
    session = ini_session.session;
    if (
        ibmpc_machine_runtime_get_reset_vector(session, &vector) != LIB_STATUS_OK ||
        vector.cs != 0xf000u || vector.ip != 0xfff0u) {
        ibmpc_machine_test_backend_setup_ini_session_close(&ini_session);
        return 1;
    }
    ibmpc_machine_test_backend_setup_ini_session_close(&ini_session);
    puts("NXVM:VM-SESSION:OK");
    return 0;
}
