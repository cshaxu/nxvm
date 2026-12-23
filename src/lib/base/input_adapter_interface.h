#ifndef BASE_INPUT_ADAPTER_INTERFACE_H
#define BASE_INPUT_ADAPTER_INTERFACE_H

#include "lib/types/input_interface.h"

/* Per-source adapter state. The Console transport itself is stateless. */
typedef struct base_keyboard_decoder {
    lib_u16 pending_high_surrogate;
    lib_u16 pending_repeat_count;
} base_keyboard_decoder;

typedef enum base_keyboard_result {
    BASE_KEYBOARD_REJECTED,
    BASE_KEYBOARD_EMITTED,
    BASE_KEYBOARD_UNMAPPED,
    BASE_KEYBOARD_CONSUMED
} base_keyboard_result;

typedef enum base_keyboard_record_kind {
    BASE_KEYBOARD_TRANSITION,
    BASE_KEYBOARD_CHARACTER,
    BASE_KEYBOARD_COMBINED
} base_keyboard_record_kind;

typedef struct base_keyboard_record {
    base_keyboard_record_kind kind;
    lib_u16 scan;
    lib_u16 key;
    lib_u16 utf16;
    lib_u8 flags;
    lib_u8 modifiers;
    lib_bool pressed;
    lib_u16 repeat_count;
} base_keyboard_record;

/* Adapter calls require live arguments. Use one zero-initialized decoder per
 * native source and reset on source handoff.
 * Window delivers EMITTED only. CONSUMED buffers a prefix or ignores a
 * non-text record. Native repetitions are expanded only after decoding. */
base_keyboard_result base_keyboard_decode(base_keyboard_decoder *state,
    const base_keyboard_record *record, lib_key_event *out_input);

/* Console retains each source unit, including incomplete characters. */
void base_keyboard_decode_console(base_keyboard_decoder *state,
    const lib_key_record *record, lib_key_event *out_input);

#endif
