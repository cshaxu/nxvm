#include "../ibmpc-machine/runtime/support/guest_input_interface.h"
#include "ibmpc-machine/runtime/machine_interface.h"
#include "lib/types/scalar_interface.h"
#include <stdio.h>

#include "support/rom/session_assets_interface.h"

#define APP_DEFAULT_TEST_HOST_CANCELLATION_F9_SCAN_CODE 0x43u
#define APP_DEFAULT_TEST_HOST_CANCELLATION_F9_VIRTUAL_KEY 0x78u

lib_i32 main(void)
{
    ibmpc_machine_runtime_instance *session = LIB_NULL;
    ibmpc_machine_test_runtime_support_guest_input_event event = { 0 };

    if (app_default_test_support_rom_default_pc_at_session_create(LIB_NULL, &session) != LIB_STATUS_OK) goto fail;
    event.kind = IBMPC_MACHINE_TEST_RUNTIME_SUPPORT_GUEST_INPUT_KEY;
    event.data.key.scan_code = APP_DEFAULT_TEST_HOST_CANCELLATION_F9_SCAN_CODE;
    event.data.key.virtual_key = APP_DEFAULT_TEST_HOST_CANCELLATION_F9_VIRTUAL_KEY;
    event.data.key.pressed = LIB_TRUE;
    if (ibmpc_machine_test_runtime_support_submit_host_input(session, &event) != LIB_STATUS_OK) goto fail;
    if (ibmpc_machine_runtime_destroy(session) != LIB_STATUS_OK) return 1;
    printf("HOST-CANCELLATION:OK\n");
    return 0;

fail:
    ibmpc_machine_runtime_destroy(session);
    return 1;
}
