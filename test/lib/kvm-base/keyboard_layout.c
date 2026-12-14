#include "lib/base/input_adapter_interface.h"

/* Deterministic layout: synthesis tests must not depend on the host session. */
lib_bool test_keyboard_map_scalar(lib_u32 scalar, base_key_input *out)
{
    if (scalar != 'a' && scalar != 'A') return LIB_FALSE;
    *out = (base_key_input){.key = 'A', .scan_code = 0x1e,
        .modifiers = scalar == 'A' ? BASE_KEY_MODIFIER_SHIFT : 0};
    return LIB_TRUE;
}
