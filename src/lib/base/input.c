#include "lib/types/memory_interface.h"
#include "lib/base/input.h"

lib_bool base_keyboard_map_scalar(lib_u32 scalar, lib_key_event *out_input)
{
    lib_u16 raw_key;
    lib_memory_set(out_input, 0, sizeof(*out_input));
    return base_keyboard_platform_map_scalar(scalar, &raw_key, &out_input->modifiers) &&
        base_keyboard_platform_transition(0u, raw_key, &out_input->scan_code, &out_input->key);
}

static base_keyboard_result base_keyboard_character(base_keyboard_decoder *state,
    lib_u16 unit, lib_u16 count, lib_key_input *output)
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
    output->physical.pressed = LIB_TRUE;
    output->repeat_count = count;
    return BASE_KEYBOARD_EMITTED;
}

base_keyboard_result base_keyboard_decode(base_keyboard_decoder *state,
    const base_keyboard_record *record, lib_key_input *out_input)
{
    lib_memory_set(out_input, 0, sizeof(*out_input));
    const lib_u16 count = record->repeat_count ? record->repeat_count : 1u;
    if (record->kind == BASE_KEYBOARD_CHARACTER)
        return base_keyboard_character(state, record->utf16, count, out_input);
    if (record->kind != BASE_KEYBOARD_TRANSITION && record->kind != BASE_KEYBOARD_COMBINED)
        return BASE_KEYBOARD_REJECTED;
    if (base_keyboard_platform_transition(record->scan, record->key,
            &out_input->physical.scan_code, &out_input->physical.key)) {
        *state = (base_keyboard_decoder){0};
        out_input->physical.modifiers = record->modifiers;
        out_input->physical.flags = record->flags & LIB_KEY_FLAG_EXTENDED;
        out_input->physical.pressed = record->pressed;
        out_input->repeat_count = record->pressed ? count : 1u;
        return BASE_KEYBOARD_EMITTED;
    }
    out_input->physical.key = 0u;
    out_input->physical.scan_code = 0u;
    if (record->kind == BASE_KEYBOARD_TRANSITION) return BASE_KEYBOARD_UNMAPPED;
    if (!record->pressed || !record->utf16) return BASE_KEYBOARD_CONSUMED;
    return base_keyboard_character(state, record->utf16, count, out_input);
}
