#include "lib/base/input.h"
#include "lib/types/os_input_interface.h"
#include "lib/types/os_scalar_interface.h"

static lib_u16 lib_base_win32_keyboard_resolve_scan(lib_u16 virtual_key)
{
    return (lib_u16)lib_win32_map_virtual_key((lib_win32_uint)virtual_key, LIB_WIN32_MAPVK_VK_TO_VSC);
}

/* Layout interpretation belongs to the Base native input adapter.  types exposes
 * only raw key-state and scan-code queries. */
lib_bool lib_base_keyboard_platform_map_scalar(lib_u32 scalar,
    lib_u16 *out_raw_key, lib_u8 *out_modifiers)
{
    lib_win32_key_state mapped;

    if (scalar > 0xffffu)
        return LIB_FALSE;
    mapped = lib_win32_key_scan((lib_win32_wchar)scalar);
    if (mapped == -1) return LIB_FALSE;
    *out_raw_key = (lib_u16)(mapped & 0xff);
    *out_modifiers = 0u;
    if (((mapped >> 8) & LIB_WIN32_KEY_SCAN_SHIFT) != 0u)
        *out_modifiers |= LIB_KEY_MODIFIER_SHIFT;
    if (((mapped >> 8) & LIB_WIN32_KEY_SCAN_CONTROL) != 0u)
        *out_modifiers |= LIB_KEY_MODIFIER_CONTROL;
    if (((mapped >> 8) & LIB_WIN32_KEY_SCAN_ALT) != 0u)
        *out_modifiers |= LIB_KEY_MODIFIER_ALT;
    return LIB_TRUE;
}

/* Native values stop at this adapter boundary.  This component decides how
 * they become neutral key identities. */
static lib_u32 lib_base_win32_keyboard_key(lib_u16 virtual_key)
{
    static const lib_u32 keys[] = {
        [LIB_WIN32_KEY_SPACE] = ' ',
        [LIB_WIN32_KEY_OEM_1] = ';',
        [LIB_WIN32_KEY_OEM_PLUS] = '=',
        [LIB_WIN32_KEY_OEM_COMMA] = ',',
        [LIB_WIN32_KEY_OEM_MINUS] = '-',
        [LIB_WIN32_KEY_OEM_PERIOD] = '.',
        [LIB_WIN32_KEY_OEM_2] = '/',
        [LIB_WIN32_KEY_OEM_3] = '`',
        [LIB_WIN32_KEY_OEM_4] = '[',
        [LIB_WIN32_KEY_OEM_5] = '\\',
        [LIB_WIN32_KEY_OEM_6] = ']',
        [LIB_WIN32_KEY_OEM_7] = '\'',
        [LIB_WIN32_KEY_BACK] = LIB_KEY_BACKSPACE,
        [LIB_WIN32_KEY_TAB] = LIB_KEY_TAB,
        [LIB_WIN32_KEY_RETURN] = LIB_KEY_ENTER,
        [LIB_WIN32_KEY_ESCAPE] = LIB_KEY_ESCAPE,
        [LIB_WIN32_KEY_SHIFT] = LIB_KEY_SHIFT,
        [LIB_WIN32_KEY_LEFT_SHIFT] = LIB_KEY_SHIFT,
        [LIB_WIN32_KEY_RIGHT_SHIFT] = LIB_KEY_SHIFT,
        [LIB_WIN32_KEY_CONTROL] = LIB_KEY_CONTROL,
        [LIB_WIN32_KEY_LEFT_CONTROL] = LIB_KEY_CONTROL,
        [LIB_WIN32_KEY_RIGHT_CONTROL] = LIB_KEY_CONTROL,
        [LIB_WIN32_KEY_ALT] = LIB_KEY_ALT,
        [LIB_WIN32_KEY_LEFT_ALT] = LIB_KEY_ALT,
        [LIB_WIN32_KEY_RIGHT_ALT] = LIB_KEY_ALT,
        [LIB_WIN32_KEY_CAPS_LOCK] = LIB_KEY_CAPS_LOCK,
        [LIB_WIN32_KEY_NUM_LOCK] = LIB_KEY_NUM_LOCK,
        [LIB_WIN32_KEY_SCROLL_LOCK] = LIB_KEY_SCROLL_LOCK,
        [LIB_WIN32_KEY_PAUSE] = LIB_KEY_PAUSE,
        [LIB_WIN32_KEY_BREAK] = LIB_KEY_BREAK,
        [LIB_WIN32_KEY_SNAPSHOT] = LIB_KEY_PRINT_SCREEN,
        [LIB_WIN32_KEY_HOME] = LIB_KEY_HOME,
        [LIB_WIN32_KEY_END] = LIB_KEY_END,
        [LIB_WIN32_KEY_PAGE_UP] = LIB_KEY_PAGE_UP,
        [LIB_WIN32_KEY_PAGE_DOWN] = LIB_KEY_PAGE_DOWN,
        [LIB_WIN32_KEY_LEFT] = LIB_KEY_LEFT,
        [LIB_WIN32_KEY_UP] = LIB_KEY_UP,
        [LIB_WIN32_KEY_RIGHT] = LIB_KEY_RIGHT,
        [LIB_WIN32_KEY_DOWN] = LIB_KEY_DOWN,
        [LIB_WIN32_KEY_INSERT] = LIB_KEY_INSERT,
        [LIB_WIN32_KEY_DELETE] = LIB_KEY_DELETE,
        [LIB_WIN32_KEY_LEFT_WINDOWS] = LIB_KEY_LEFT_WINDOWS,
        [LIB_WIN32_KEY_RIGHT_WINDOWS] = LIB_KEY_RIGHT_WINDOWS,
        [LIB_WIN32_KEY_APPS] = LIB_KEY_MENU,
        [LIB_WIN32_KEY_MULTIPLY] = LIB_KEY_KEYPAD_MULTIPLY,
        [LIB_WIN32_KEY_ADD] = LIB_KEY_KEYPAD_ADD,
        [LIB_WIN32_KEY_SUBTRACT] = LIB_KEY_KEYPAD_SUBTRACT,
        [LIB_WIN32_KEY_DECIMAL] = LIB_KEY_KEYPAD_DECIMAL,
        [LIB_WIN32_KEY_DIVIDE] = LIB_KEY_KEYPAD_DIVIDE,
    };
    if ((virtual_key >= LIB_WIN32_KEY_0 && virtual_key <= LIB_WIN32_KEY_9) ||
        (virtual_key >= LIB_WIN32_KEY_A && virtual_key <= LIB_WIN32_KEY_Z))
        return virtual_key;
    if (virtual_key >= LIB_WIN32_KEY_NUMPAD_0 && virtual_key <= LIB_WIN32_KEY_NUMPAD_9)
        return LIB_KEY_KEYPAD_0 + virtual_key - LIB_WIN32_KEY_NUMPAD_0;
    if (virtual_key >= LIB_WIN32_KEY_F1 && virtual_key <= LIB_WIN32_KEY_F12)
        return LIB_KEY_F1 + virtual_key - LIB_WIN32_KEY_F1;
    if (virtual_key >= LIB_WIN32_KEY_F13 && virtual_key <= LIB_WIN32_KEY_F24)
        return LIB_KEY_F13 + virtual_key - LIB_WIN32_KEY_F13;
    return virtual_key < sizeof(keys) / sizeof(keys[0]) ? keys[virtual_key] : 0u;
}

lib_bool lib_base_keyboard_platform_transition(lib_u16 scan, lib_u16 raw_key,
    lib_u16 *out_scan, lib_u32 *out_key)
{
    if (scan == 0u) scan = lib_base_win32_keyboard_resolve_scan(raw_key);
    *out_scan = scan & 0xffu;
    *out_key = lib_base_win32_keyboard_key(raw_key);
    return scan != 0u && *out_key != 0u;
}
