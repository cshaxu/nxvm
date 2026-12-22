#include "../../x86-nxvm/machine/support/guest_input_interface.h"
#include "x86-nxvm/machine/machine_interface.h"
#include "lib/types/scalar_interface.h"
#include <stdio.h>

#include "../support/rom/session_assets_interface.h"

#define VM_HOST_CANCELLATION_F9_SCAN_CODE 0x43u
#define VM_HOST_CANCELLATION_F9_VIRTUAL_KEY 0x78u

lib_i32 main(void)
{
    x86_nxvm_machine *session = LIB_NULL;
    x86_nxvm_test_guest_input_event event = { 0 };

    if (vm_test_default_pc_at_session_create(LIB_NULL, &session) != LIB_STATUS_OK) goto fail;
    event.kind = X86_NXVM_TEST_GUEST_INPUT_KEY;
    event.data.key.scan_code = VM_HOST_CANCELLATION_F9_SCAN_CODE;
    event.data.key.virtual_key = VM_HOST_CANCELLATION_F9_VIRTUAL_KEY;
    event.data.key.pressed = LIB_TRUE;
    if (vm_test_submit_host_input(session, &event) != LIB_STATUS_OK) goto fail;
    if (x86_nxvm_machine_destroy(session) != LIB_STATUS_OK) return 1;
    printf("HOST-CANCELLATION:OK\n");
    return 0;

fail:
    x86_nxvm_machine_destroy(session);
    return 1;
}
