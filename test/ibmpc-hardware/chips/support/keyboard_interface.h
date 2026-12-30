#ifndef IBMPC_HARDWARE_TEST_CHIPS_SUPPORT_KEYBOARD_INTERFACE_H
#define IBMPC_HARDWARE_TEST_CHIPS_SUPPORT_KEYBOARD_INTERFACE_H

#include "ibmpc-hardware/chips/keyboard/keyboard_interface.h"

static inline lib_bool ibmpc_hardware_test_chips_support_repeat_due_in(const ibmpc_hardware_chips_keyboard_device *keyboard, lib_u32 ticks)
{
    const ibmpc_hardware_chips_keyboard_signals signals = ibmpc_hardware_chips_keyboard_get_signals(keyboard);

    return signals.repeat_bytes != 0u && signals.repeat_ticks == ticks;
}

#endif
