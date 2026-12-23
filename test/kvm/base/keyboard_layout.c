#include "lib/base/input_adapter_interface.h"

/* Deterministic layout: synthesis tests must not depend on the host session. */
lib_bool test_keyboard_map_scalar(lib_u32 scalar, lib_key_event *out)
{
    if (scalar != 'a' && scalar != 'A') return LIB_FALSE;
    *out = (lib_key_event){.key = 'A', .scan_code = 0x1e,
        .modifiers = scalar == 'A' ? LIB_KEY_MODIFIER_SHIFT : 0};
    return LIB_TRUE;
}
