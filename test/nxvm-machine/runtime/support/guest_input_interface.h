#ifndef NXVM_TEST_GUEST_INPUT_H
#define NXVM_TEST_GUEST_INPUT_H
#include "lib/types/scalar_interface.h"
#include "nxvm-machine/runtime/machine_interface.h"

typedef enum nxvm_test_guest_input_kind {
    NXVM_TEST_GUEST_INPUT_KEY,
    NXVM_TEST_GUEST_INPUT_RELATIVE_MOUSE
} nxvm_test_guest_input_kind;

typedef struct nxvm_test_guest_input_event {
    nxvm_test_guest_input_kind kind;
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
} nxvm_test_guest_input_event;

/* Legacy fixture records only. Production receives KVM events through the
 * Emulator driver; uncomposed synchronous tests use that same delivery body. */
lib_status vm_test_submit_host_input(nxvm_machine *session,
    const nxvm_test_guest_input_event *event);

#endif
