#ifndef LIB_BASE_INPUT_ADAPTER_INTERFACE_H
#define LIB_BASE_INPUT_ADAPTER_INTERFACE_H

#include "lib/types/input_interface.h"

/* Per-source adapter state. The Console transport itself is stateless. */
typedef struct lib_base_keyboard_decoder {
    lib_u16 pending_high_surrogate;
    lib_u16 pending_repeat_count;
} lib_base_keyboard_decoder;

typedef enum lib_base_keyboard_result {
    LIB_BASE_KEYBOARD_REJECTED,
    LIB_BASE_KEYBOARD_EMITTED,
    LIB_BASE_KEYBOARD_UNMAPPED,
    LIB_BASE_KEYBOARD_CONSUMED
} lib_base_keyboard_result;

typedef enum lib_base_keyboard_record_kind {
    LIB_BASE_KEYBOARD_TRANSITION,
    LIB_BASE_KEYBOARD_CHARACTER,
    LIB_BASE_KEYBOARD_COMBINED
} lib_base_keyboard_record_kind;

typedef struct lib_base_keyboard_record {
    lib_base_keyboard_record_kind kind;
    lib_u16 scan;
    lib_u16 key;
    lib_u16 utf16;
    lib_u8 flags;
    lib_u8 modifiers;
    lib_bool pressed;
    lib_u16 repeat_count;
} lib_base_keyboard_record;

/* Adapter calls require live arguments. Use one zero-initialized decoder per
 * native source and reset on source handoff.
 * Window delivers EMITTED only. CONSUMED buffers a prefix or ignores a
 * non-text record. Native repetitions are expanded only after decoding. */
lib_base_keyboard_result lib_base_keyboard_decode(lib_base_keyboard_decoder *state,
    const lib_base_keyboard_record *record, lib_key_event *out_input);

/* Console retains each source unit, including incomplete characters. */
void lib_base_keyboard_decode_console(lib_base_keyboard_decoder *state,
    const lib_key_record *record, lib_key_event *out_input);

#endif
