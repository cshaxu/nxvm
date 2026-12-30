#include "guest_input_interface.h"
#include "ibmpc-machine/runtime/machine_private.h"

lib_status ibmpc_machine_test_runtime_support_submit_host_input(ibmpc_machine_runtime_instance *session,
    const ibmpc_machine_test_runtime_support_guest_input_event *event)
{
    kvm_types_input_event input = {0};

    if (session == LIB_NULL || !session->active) return LIB_STATUS_INVALID_STATE;
    if (event == LIB_NULL || (event->kind != IBMPC_MACHINE_TEST_RUNTIME_SUPPORT_GUEST_INPUT_KEY &&
        event->kind != IBMPC_MACHINE_TEST_RUNTIME_SUPPORT_GUEST_INPUT_RELATIVE_MOUSE))
        return LIB_STATUS_INVALID_ARGUMENT;
    if (event->kind == IBMPC_MACHINE_TEST_RUNTIME_SUPPORT_GUEST_INPUT_KEY) {
        input.type = KVM_TYPES_EVENT_KEY;
        input.data.key.scan_code = event->data.key.scan_code;
        input.data.key.key = event->data.key.virtual_key;
        input.data.key.pressed = event->data.key.pressed;
    } else {
        input.type = KVM_TYPES_EVENT_MOUSE;
        input.data.mouse.delta_x = event->data.relative_mouse.delta_x;
        input.data.mouse.delta_y = event->data.relative_mouse.delta_y;
        input.data.mouse.buttons = event->data.relative_mouse.buttons;
    }
    if (session->executor != LIB_NULL)
        return emulator_machine_enqueue_input(session->executor, &input);
    return ibmpc_machine_runtime_deliver_emulator_input(session, &input);
}
