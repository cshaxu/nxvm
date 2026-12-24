#include "lib/window/win32/input.h"
#include "lib/types/os_input_interface.h"
#include "lib/types/input_interface.h"

lib_u8 lib_window_win32_modifiers_from_key_state(void)
{
    lib_u8 modifiers = 0u;

    if ((lib_win32_get_key_state(LIB_WIN32_KEY_CONTROL) & 0x8000) != 0)
        modifiers |= LIB_KEY_MODIFIER_CONTROL;
    if ((lib_win32_get_key_state(LIB_WIN32_KEY_ALT) & 0x8000) != 0)
        modifiers |= LIB_KEY_MODIFIER_ALT;
    if ((lib_win32_get_key_state(LIB_WIN32_KEY_SHIFT) & 0x8000) != 0)
        modifiers |= LIB_KEY_MODIFIER_SHIFT;
    return modifiers;
}

lib_u8 lib_window_win32_keyboard_flags_from_lparam(lib_u64 message_lparam)
{
    return (message_lparam & 0x01000000u) != 0u ? LIB_KEY_FLAG_EXTENDED : 0u;
}
