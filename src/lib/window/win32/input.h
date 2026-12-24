#ifndef LIB_WINDOW_WIN32_INPUT_H
#define LIB_WINDOW_WIN32_INPUT_H

#include "lib/window/window_interface.h"

/* Window messages expose no per-record modifier mask, so the Window leaf
 * samples its own native input state before submitting a transition. Chord
 * ownership and matching remain with the caller. */
lib_u8 lib_window_win32_modifiers_from_key_state(void);
lib_u8 lib_window_win32_keyboard_flags_from_lparam(lib_u64 message_lparam);

#endif
