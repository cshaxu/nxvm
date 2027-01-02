#ifndef LIB_BASE_TEST_LAYOUT_PROBE_H
#define LIB_BASE_TEST_LAYOUT_PROBE_H

#include "lib/base/input.h"

static lib_u8 lib_base_test_layout_modifiers;

lib_bool lib_base_keyboard_platform_map_scalar(lib_u32 scalar, lib_u16 *out_raw, lib_u8 *out_modifiers)
{
    if (scalar != 'a') return LIB_FALSE;
    *out_raw = 'A';
    *out_modifiers = lib_base_test_layout_modifiers;
    return LIB_TRUE;
}

lib_bool lib_base_keyboard_platform_transition(lib_u16 scan, lib_u16 raw, lib_u16 *out_scan, lib_u32 *out_key)
{
    (void)scan;
    *out_scan = 0x1eu;
    *out_key = raw;
    return LIB_TRUE;
}

#endif
