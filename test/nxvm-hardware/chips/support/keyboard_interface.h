#ifndef NXVM_TEST_CHIPS_KEYBOARD_H
#define NXVM_TEST_CHIPS_KEYBOARD_H

#include "nxvm-hardware/chips/keyboard/keyboard_interface.h"

static inline lib_bool repeat_due_in(const nxvm_hardware_chips_keyboard_device *keyboard, lib_u32 ticks)
{
    const nxvm_hardware_chips_keyboard_signals signals = nxvm_hardware_chips_keyboard_get_signals(keyboard);

    return signals.repeat_bytes != 0u && signals.repeat_ticks == ticks;
}

#endif
