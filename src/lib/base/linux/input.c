#include "lib/types/scalar_interface.h"
#include "lib/base/linux/input.h"
#include "lib/base/input.h"

static const lib_u32 base_linux_keys[] = {
    [BASE_LINUX_KEY_ENTER] = BASE_KEY_ENTER,
    [BASE_LINUX_KEY_BACKSPACE] = BASE_KEY_BACKSPACE,
    [BASE_LINUX_KEY_F1] = BASE_KEY_F1,
    [BASE_LINUX_KEY_F2] = BASE_KEY_F2,
    [BASE_LINUX_KEY_F3] = BASE_KEY_F3,
    [BASE_LINUX_KEY_F4] = BASE_KEY_F4,
    [BASE_LINUX_KEY_F5] = BASE_KEY_F5,
    [BASE_LINUX_KEY_F6] = BASE_KEY_F6,
    [BASE_LINUX_KEY_F7] = BASE_KEY_F7,
    [BASE_LINUX_KEY_F8] = BASE_KEY_F8,
    [BASE_LINUX_KEY_F9] = BASE_KEY_F9,
    [BASE_LINUX_KEY_F10] = BASE_KEY_F10,
    [BASE_LINUX_KEY_F11] = BASE_KEY_F11,
    [BASE_LINUX_KEY_F12] = BASE_KEY_F12,
    [BASE_LINUX_KEY_UP] = BASE_KEY_UP,
    [BASE_LINUX_KEY_DOWN] = BASE_KEY_DOWN,
    [BASE_LINUX_KEY_LEFT] = BASE_KEY_LEFT,
    [BASE_LINUX_KEY_RIGHT] = BASE_KEY_RIGHT,
    [BASE_LINUX_KEY_HOME] = BASE_KEY_HOME,
    [BASE_LINUX_KEY_END] = BASE_KEY_END,
    [BASE_LINUX_KEY_PAGE_UP] = BASE_KEY_PAGE_UP,
    [BASE_LINUX_KEY_PAGE_DOWN] = BASE_KEY_PAGE_DOWN,
    [BASE_LINUX_KEY_INSERT] = BASE_KEY_INSERT,
    [BASE_LINUX_KEY_DELETE] = BASE_KEY_DELETE,
};

lib_bool base_keyboard_platform_transition(lib_u16 scan, lib_u16 raw_key,
    lib_u16 *out_scan, lib_u32 *out_key)
{
    (void)scan;
    *out_scan = 0u;
    *out_key = raw_key < sizeof(base_linux_keys) / sizeof(base_linux_keys[0]) ?
        base_linux_keys[raw_key] : 0u;
    return *out_key != 0u;
}

lib_bool base_keyboard_platform_map_scalar(lib_u32 scalar,
    lib_u16 *out_raw_key, lib_u8 *out_modifiers)
{
    /* Terminal text has no portable physical-key layout: use TEXT delivery. */
    (void)scalar; (void)out_raw_key; (void)out_modifiers;
    return LIB_FALSE;
}
