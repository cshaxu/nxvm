#ifndef NXVM_MACHINE_TEST_RUNTIME_SUPPORT_GUEST_INPUT_INTERFACE_H
#define NXVM_MACHINE_TEST_RUNTIME_SUPPORT_GUEST_INPUT_INTERFACE_H
#include "lib/types/scalar_interface.h"
#include "nxvm-machine/runtime/machine_interface.h"

typedef enum nxvm_machine_test_runtime_support_guest_input_kind {
    NXVM_MACHINE_TEST_RUNTIME_SUPPORT_GUEST_INPUT_KEY,
    NXVM_MACHINE_TEST_RUNTIME_SUPPORT_GUEST_INPUT_RELATIVE_MOUSE
} nxvm_machine_test_runtime_support_guest_input_kind;

typedef struct nxvm_machine_test_runtime_support_guest_input_event {
    nxvm_machine_test_runtime_support_guest_input_kind kind;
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
} nxvm_machine_test_runtime_support_guest_input_event;

/* Legacy fixture records only. Production receives KVM events through the
 * Emulator driver; uncomposed synchronous tests use that same delivery body. */
lib_status nxvm_machine_test_runtime_support_submit_host_input(nxvm_machine_runtime_instance *session,
    const nxvm_machine_test_runtime_support_guest_input_event *event);

#endif
