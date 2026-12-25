#include "../nxvm-machine/runtime/support/guest_input_interface.h"
#include "nxvm-machine/runtime/machine_interface.h"
#include "lib/types/scalar_interface.h"
#include <stdio.h>

#include "support/rom/session_assets_interface.h"

#define APP_NXVM_TEST_HOST_CANCELLATION_F9_SCAN_CODE 0x43u
#define APP_NXVM_TEST_HOST_CANCELLATION_F9_VIRTUAL_KEY 0x78u

lib_i32 main(void)
{
    nxvm_machine_runtime_instance *session = LIB_NULL;
    nxvm_machine_test_runtime_support_guest_input_event event = { 0 };

    if (app_nxvm_test_support_rom_default_pc_at_session_create(LIB_NULL, &session) != LIB_STATUS_OK) goto fail;
    event.kind = NXVM_MACHINE_TEST_RUNTIME_SUPPORT_GUEST_INPUT_KEY;
    event.data.key.scan_code = APP_NXVM_TEST_HOST_CANCELLATION_F9_SCAN_CODE;
    event.data.key.virtual_key = APP_NXVM_TEST_HOST_CANCELLATION_F9_VIRTUAL_KEY;
    event.data.key.pressed = LIB_TRUE;
    if (nxvm_machine_test_runtime_support_submit_host_input(session, &event) != LIB_STATUS_OK) goto fail;
    if (nxvm_machine_runtime_destroy(session) != LIB_STATUS_OK) return 1;
    printf("HOST-CANCELLATION:OK\n");
    return 0;

fail:
    nxvm_machine_runtime_destroy(session);
    return 1;
}
