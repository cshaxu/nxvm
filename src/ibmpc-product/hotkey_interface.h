#ifndef IBMPC_PRODUCT_HOTKEY_H
#define IBMPC_PRODUCT_HOTKEY_H

#include "emulator/machine/machine_interface.h"
#include "emulator/session/result_interface.h"

/* Standalone PC key sequences. The caller owns Pause and its own extensions. */
lib_bool ibmpc_product_hotkey_handle(emulator_machine *machine,
    emulator_session_machine_state state, const lib_u8 *identifier,
    emulator_session_command_result *out_result);

#endif
