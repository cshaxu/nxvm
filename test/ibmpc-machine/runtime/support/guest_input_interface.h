#ifndef IBMPC_MACHINE_TEST_RUNTIME_SUPPORT_GUEST_INPUT_INTERFACE_H
#define IBMPC_MACHINE_TEST_RUNTIME_SUPPORT_GUEST_INPUT_INTERFACE_H
#include "lib/types/scalar_interface.h"
#include "ibmpc-machine/runtime/machine_interface.h"

typedef enum ibmpc_machine_test_runtime_support_guest_input_kind {
    IBMPC_MACHINE_TEST_RUNTIME_SUPPORT_GUEST_INPUT_KEY,
    IBMPC_MACHINE_TEST_RUNTIME_SUPPORT_GUEST_INPUT_RELATIVE_MOUSE
} ibmpc_machine_test_runtime_support_guest_input_kind;

typedef struct ibmpc_machine_test_runtime_support_guest_input_event {
    ibmpc_machine_test_runtime_support_guest_input_kind kind;
    union {
        struct {
            lib_u16 scan_code;
            lib_u16 virtual_key;
            lib_i32 pressed;
        } key;
        struct {
            lib_i16 delta_x;
            lib_i16 delta_y;
            lib_u8 buttons;
        } relative_mouse;
    } data;
} ibmpc_machine_test_runtime_support_guest_input_event;

/* Legacy fixture records only. Production receives KVM events through the
 * Emulator driver; uncomposed synchronous tests use that same delivery body. */
lib_status ibmpc_machine_test_runtime_support_submit_host_input(ibmpc_machine_runtime_instance *session,
    const ibmpc_machine_test_runtime_support_guest_input_event *event);

#endif
