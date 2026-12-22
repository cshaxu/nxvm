#include "lib/types/memory_interface.h"
#include "lib/base/input.h"

lib_bool base_keyboard_map_scalar(lib_u32 scalar, base_key_input *output)
{
    lib_u16 raw_key;
    if (output == LIB_NULL) return LIB_FALSE;
    lib_memory_set(output, 0, sizeof(*output));
    return base_keyboard_platform_map_scalar(scalar, &raw_key, &output->modifiers) &&
        base_keyboard_platform_transition(0u, raw_key, &output->scan_code, &output->key);
}

static base_keyboard_result base_keyboard_character(base_keyboard_decoder *state,
    lib_u16 unit, lib_u16 count, base_key_input *output)
{
    const base_keyboard_decoder prior = *state;
    lib_u32 scalar = unit;
    *state = (base_keyboard_decoder){0};
    /* Each surrogate carries ten payload bits. */
    if ((unit & 0xfc00u) == 0xd800u) {
        state->pending_high_surrogate = unit;
        state->pending_repeat_count = count;
        return BASE_KEYBOARD_CONSUMED;
    }
    if ((unit & 0xfc00u) == 0xdc00u) {
        if (!prior.pending_high_surrogate || count != prior.pending_repeat_count)
            return BASE_KEYBOARD_REJECTED;
        scalar = 0x10000u + (((lib_u32)prior.pending_high_surrogate - 0xd800u) << 10u) +
            (unit - 0xdc00u);
    }
    if (!scalar) return BASE_KEYBOARD_REJECTED;
    output->scalar = scalar;
    output->pressed = LIB_TRUE;
    output->repeat_count = count;
    return BASE_KEYBOARD_EMITTED;
}

base_keyboard_result base_keyboard_decode(base_keyboard_decoder *state,
    const base_keyboard_record *record, base_key_input *output)
{
    if (state == LIB_NULL || record == LIB_NULL || output == LIB_NULL)
        return BASE_KEYBOARD_REJECTED;
    lib_memory_set(output, 0, sizeof(*output));
    const lib_u16 count = record->repeat_count ? record->repeat_count : 1u;
    if (record->kind == BASE_KEYBOARD_CHARACTER)
        return base_keyboard_character(state, record->utf16, count, output);
    if (record->kind != BASE_KEYBOARD_TRANSITION && record->kind != BASE_KEYBOARD_COMBINED)
        return BASE_KEYBOARD_REJECTED;
    if (base_keyboard_platform_transition(record->scan, record->key,
            &output->scan_code, &output->key)) {
        *state = (base_keyboard_decoder){0};
        output->modifiers = record->modifiers;
        output->extended = (record->flags & BASE_KEY_FLAG_EXTENDED) != 0u;
        output->pressed = record->pressed;
        output->repeat_count = record->pressed ? count : 1u;
        return BASE_KEYBOARD_EMITTED;
    }
    output->key = 0u;
    output->scan_code = 0u;
    if (record->kind == BASE_KEYBOARD_TRANSITION) return BASE_KEYBOARD_UNMAPPED;
    if (!record->pressed || !record->utf16) return BASE_KEYBOARD_CONSUMED;
    return base_keyboard_character(state, record->utf16, count, output);
}
