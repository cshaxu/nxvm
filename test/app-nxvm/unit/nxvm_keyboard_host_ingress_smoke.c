#include "../../x86-nxvm/machine/support/guest_input_interface.h"
#include "x86-nxvm/machine/machine_interface.h"
#include "lib/types/scalar_interface.h"
#include <stdio.h>

#include "../support/rom/session_assets_interface.h"

lib_i32 main(void)
{
    x86_nxvm_machine *session = LIB_NULL;
    x86_nxvm_test_guest_input_event event = {0};

    if (vm_test_default_pc_at_session_create(LIB_NULL, &session) != LIB_STATUS_OK) goto fail;
    event.kind = X86_NXVM_TEST_GUEST_INPUT_KEY;
    event.data.key.scan_code = 0x2au;
    event.data.key.virtual_key = 0x10u;
    event.data.key.pressed = LIB_TRUE;
    if (vm_test_submit_host_input(session, &event) != LIB_STATUS_OK) goto fail;
    if (vm_test_submit_host_input(session, &event) != LIB_STATUS_OK) goto fail;
    event.data.key.scan_code = 0x3bu;
    event.data.key.virtual_key = 0x70u;
    if (vm_test_submit_host_input(session, &event) != LIB_STATUS_OK) goto fail;
    event.data.key.scan_code = 0x1eu;
    event.data.key.virtual_key = 'A';
    if (vm_test_submit_host_input(session, &event) != LIB_STATUS_OK) goto fail;
    event.data.key.pressed = LIB_FALSE;
    if (vm_test_submit_host_input(session, &event) != LIB_STATUS_OK) goto fail;
    event.kind = (x86_nxvm_test_guest_input_kind)2;
    if (vm_test_submit_host_input(session, &event) != LIB_STATUS_INVALID_ARGUMENT) goto fail;
    if (x86_nxvm_machine_destroy(session) != LIB_STATUS_OK) return 1;
    printf("HOST-INGRESS:OK\n");
    return 0;

fail:
    x86_nxvm_machine_destroy(session);
    return 1;
}
