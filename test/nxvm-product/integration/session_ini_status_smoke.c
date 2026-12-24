#include "lib/types/scalar_interface.h"
#include "lib/types/file_interface.h"

#include "../setup/session_ini_interface.h"

static lib_status nxvm_product_test_integration_session_ini_reject_transform(nxvm_product_test_setup_ini_session *session,
    void *opaque)
{
    (void)session;
    (void)opaque;
    return LIB_STATUS_UNSUPPORTED;
}

int main(int argc, char **argv)
{
    nxvm_product_test_setup_ini_session session = {0};

    if (nxvm_product_test_setup_ini_session_restart(&session) != LIB_STATUS_INVALID_ARGUMENT ||
        session.session != LIB_NULL || session.emulator_machine != LIB_NULL)
        return 1;
    if (argc != 3 || nxvm_product_test_setup_ini_session_open_with_overlay_transform(argv[1],
            argv[2], nxvm_product_test_integration_session_ini_reject_transform, LIB_NULL, &session) !=
            LIB_STATUS_UNSUPPORTED || session.session != LIB_NULL ||
        session.emulator_machine != LIB_NULL)
        return 2;
    nxvm_product_test_setup_ini_session_close(&session);
    lib_c_printf("CORE:SESSION-INI-STATUS:OK\n");
    return 0;
}
