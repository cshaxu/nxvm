#include "lib/types/scalar_interface.h"
#include <stdio.h>

#include "x86-core-base/machine/machine_interface.h"
#include "test/x86-nxvm/setup/session_ini_interface.h"

lib_i32 main(lib_i32 argc, char **argv)
{
    integration_ini_session ini_session;
    x86_nxvm_machine_reset_vector vector;
    x86_nxvm_machine *session;

    if (argc != 3 || integration_ini_session_open(argv[1], argv[2],
            &ini_session) != LIB_STATUS_OK) return 77;
    session = ini_session.session;
    if (
        x86_nxvm_machine_get_reset_vector(session, &vector) != LIB_STATUS_OK ||
        vector.cs != 0xf000u || vector.ip != 0xfff0u) {
        integration_ini_session_close(&ini_session);
        return 1;
    }
    integration_ini_session_close(&ini_session);
    puts("NXVM:VM-SESSION:OK");
    return 0;
}
