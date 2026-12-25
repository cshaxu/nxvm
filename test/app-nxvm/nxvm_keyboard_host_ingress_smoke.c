#include "../nxvm-machine/runtime/support/guest_input_interface.h"
#include "nxvm-machine/runtime/machine_interface.h"
#include "lib/types/scalar_interface.h"
#include <stdio.h>

#include "support/rom/session_assets_interface.h"

lib_i32 main(void)
{
    nxvm_machine_runtime_instance *session = LIB_NULL;
    nxvm_machine_test_runtime_support_guest_input_event event = {0};

    if (app_nxvm_test_support_rom_default_pc_at_session_create(LIB_NULL, &session) != LIB_STATUS_OK) goto fail;
    event.kind = NXVM_MACHINE_TEST_RUNTIME_SUPPORT_GUEST_INPUT_KEY;
    event.data.key.scan_code = 0x2au;
    event.data.key.virtual_key = 0x10u;
    event.data.key.pressed = LIB_TRUE;
    if (nxvm_machine_test_runtime_support_submit_host_input(session, &event) != LIB_STATUS_OK) goto fail;
    if (nxvm_machine_test_runtime_support_submit_host_input(session, &event) != LIB_STATUS_OK) goto fail;
    event.data.key.scan_code = 0x3bu;
    event.data.key.virtual_key = 0x70u;
    if (nxvm_machine_test_runtime_support_submit_host_input(session, &event) != LIB_STATUS_OK) goto fail;
    event.data.key.scan_code = 0x1eu;
    event.data.key.virtual_key = 'A';
    if (nxvm_machine_test_runtime_support_submit_host_input(session, &event) != LIB_STATUS_OK) goto fail;
    event.data.key.pressed = LIB_FALSE;
    if (nxvm_machine_test_runtime_support_submit_host_input(session, &event) != LIB_STATUS_OK) goto fail;
    event.kind = (nxvm_machine_test_runtime_support_guest_input_kind)2;
    if (nxvm_machine_test_runtime_support_submit_host_input(session, &event) != LIB_STATUS_INVALID_ARGUMENT) goto fail;
    if (nxvm_machine_runtime_destroy(session) != LIB_STATUS_OK) return 1;
    printf("HOST-INGRESS:OK\n");
    return 0;

fail:
    nxvm_machine_runtime_destroy(session);
    return 1;
}
