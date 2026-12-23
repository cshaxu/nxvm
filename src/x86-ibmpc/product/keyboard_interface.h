#ifndef X86_IBMPC_PRODUCT_KEYBOARD_H
#define X86_IBMPC_PRODUCT_KEYBOARD_H

#include "emulator/machine/machine_interface.h"
#include "emulator/session/session_interface.h"
#include "lib/kvm-types/event_interface.h"
#include "lib/kvm-base/hotkey_interface.h"

/* Guest key sequences and hotkey delivery. */
lib_bool x86_ibmpc_product_keyboard_deliver_input(void *context,
    const kvm_input_event *event);
lib_bool x86_ibmpc_product_keyboard_release_ctrl_alt(kvm_input_sink sink, void *context);
lib_bool x86_ibmpc_product_keyboard_submit_ctrl_alt_del(kvm_input_sink sink, void *context);

lib_bool x86_ibmpc_product_keyboard_handle_hotkey(emulator_machine *machine,
    emulator_session_machine_state state, const lib_u8 *identifier,
    emulator_session_command_result *out_result);

#endif
