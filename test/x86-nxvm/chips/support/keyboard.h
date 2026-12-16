#ifndef X86_NXVM_TEST_CHIPS_KEYBOARD_H
#define X86_NXVM_TEST_CHIPS_KEYBOARD_H

#include "x86-nxvm/chips/keyboard/keyboard_interface.h"

static inline lib_bool repeat_due_in(const x86_keyboard *keyboard, lib_u32 ticks)
{
    const x86_keyboard_signals signals = x86_keyboard_get_signals(keyboard);

    return signals.repeat_bytes != 0u && signals.repeat_ticks == ticks;
}

#endif
