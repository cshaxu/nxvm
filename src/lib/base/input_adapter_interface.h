#ifndef BASE_INPUT_ADAPTER_INTERFACE_H
#define BASE_INPUT_ADAPTER_INTERFACE_H

#include "lib/base/input_interface.h"

/* Internal Lib native-adapter support, not a portable application input API.
 * Only selected native producers interpret these copied native key/scan/UTF-16
 * fields. Public Console/KVM consumers receive base_key_input instead. */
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
 * Only EMITTED delivers input. CONSUMED buffers a prefix or ignores a
 * non-text record. Native repetitions are expanded only after decoding. */
base_keyboard_result base_keyboard_decode(base_keyboard_decoder *state,
    const base_keyboard_record *record, base_key_input *out_input);

/* Host layout query with neutral results; false permits Unicode TEXT fallback. */
lib_bool base_keyboard_map_scalar(lib_u32 scalar, base_key_input *out_input);

#endif
