#include "../../../ibmpc-machine/runtime/support/session_checks_interface.h"
#include "ibmpc-machine/runtime/machine_interface.h"
#include "lib/types/scalar_interface.h"
#include <stdio.h>

#include "test/ibmpc-machine/backend/setup/session_ini_interface.h"

static lib_i32 dll_nxvm_test_integration_dos_verify(const char *directory, const char *file_name)
{
    ibmpc_machine_test_backend_setup_ini_session ini_session;
    ibmpc_machine_runtime_reset_vector vector;
    ibmpc_machine_runtime_instance *session;

    if (ibmpc_machine_test_backend_setup_ini_session_open(directory, file_name, &ini_session) != LIB_STATUS_OK) {
        return -1;
    }
    session = ini_session.session;
    if (
        ibmpc_machine_test_runtime_support_session_running(session)) {
        ibmpc_machine_test_backend_setup_ini_session_close(&ini_session);
        return 1;
    }
    (void)ibmpc_machine_test_runtime_support_session_reset(session);
    if (ibmpc_machine_test_runtime_support_session_eject_floppy(session) ||
        ibmpc_machine_test_runtime_support_session_eject_disk(session) ||
        ibmpc_machine_runtime_get_reset_vector(session, &vector) != LIB_STATUS_OK ||
        vector.cs != 0xf000u || vector.ip != 0xfff0u) {
        ibmpc_machine_test_backend_setup_ini_session_close(&ini_session);
        return 1;
    }
    ibmpc_machine_test_backend_setup_ini_session_close(&ini_session);
    return 0;
}

lib_i32 main(lib_i32 argc, char **argv)
{
    lib_i32 floppy_result;
    lib_i32 fixed_disk_result;

    if (argc != 4) return 1;
    floppy_result = dll_nxvm_test_integration_dos_verify(argv[1], argv[2]);
    fixed_disk_result = dll_nxvm_test_integration_dos_verify(argv[1], argv[3]);
    if (floppy_result < 0 || fixed_disk_result < 0) return 77;
    if (floppy_result != 0 || fixed_disk_result != 0) return 1;
    puts("NXVM:NXVM-PC-AT:OK");
    return 0;
}
