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
    lib_u16 unit, lib_u16 count, lib_key_event *output)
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
    return BASE_KEYBOARD_EMITTED;
}

base_keyboard_result base_keyboard_decode(base_keyboard_decoder *state,
    const base_keyboard_record *record, lib_key_event *out_input)
{
    *out_input = (lib_key_event){
        .virtual_key = record->key, .source_scan_code = record->scan,
        .utf16 = record->utf16, .pressed = record->pressed,
        .repeat_count = record->repeat_count
    };
    const lib_u16 count = record->repeat_count ? record->repeat_count : 1u;
    if (record->kind == BASE_KEYBOARD_CHARACTER)
        return base_keyboard_character(state, record->utf16, count, out_input);
    if (record->kind != BASE_KEYBOARD_TRANSITION && record->kind != BASE_KEYBOARD_COMBINED)
        return BASE_KEYBOARD_REJECTED;
    if (base_keyboard_platform_transition(record->scan, record->key,
            &out_input->scan_code, &out_input->key)) {
        *state = (base_keyboard_decoder){0};
        out_input->modifiers = record->modifiers;
        out_input->flags = record->flags & LIB_KEY_FLAG_EXTENDED;
        return BASE_KEYBOARD_EMITTED;
    }
    out_input->key = 0u;
    out_input->scan_code = 0u;
    if (record->kind == BASE_KEYBOARD_TRANSITION) return BASE_KEYBOARD_UNMAPPED;
    if (!record->pressed || !record->utf16) return BASE_KEYBOARD_CONSUMED;
    return base_keyboard_character(state, record->utf16, count, out_input);
}

void base_keyboard_decode_console(base_keyboard_decoder *state,
    const lib_key_record *record, lib_key_event *out_input)
{
    const lib_u32 control = record->control_state;
    base_keyboard_record input = {
        .kind = BASE_KEYBOARD_COMBINED,
        .key = record->virtual_key, .scan = record->scan_code,
        .utf16 = record->utf16, .pressed = record->pressed,
        .repeat_count = record->repeat_count
    };
    if (control & LIB_KEY_STATE_EXTENDED) input.flags = LIB_KEY_FLAG_EXTENDED;
    if (control & (LIB_KEY_STATE_LEFT_CONTROL | LIB_KEY_STATE_RIGHT_CONTROL))
        input.modifiers |= LIB_KEY_MODIFIER_CONTROL;
    if (control & (LIB_KEY_STATE_LEFT_ALT | LIB_KEY_STATE_RIGHT_ALT))
        input.modifiers |= LIB_KEY_MODIFIER_ALT;
    if (control & LIB_KEY_STATE_SHIFT) input.modifiers |= LIB_KEY_MODIFIER_SHIFT;
    (void)base_keyboard_decode(state, &input, out_input);
    out_input->control_state = control;
}
