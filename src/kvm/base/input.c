#include "kvm/base/input_interface.h"

lib_base_keyboard_result kvm_base_keyboard_submit_record(lib_base_keyboard_decoder *state,
    const lib_base_keyboard_record *record, kvm_types_input_sink sink, void *context)
{
    kvm_types_input_event event = { .type = KVM_TYPES_EVENT_KEY };
    if (sink == LIB_NULL) return LIB_BASE_KEYBOARD_REJECTED;
    lib_base_keyboard_result result = lib_base_keyboard_decode(state, record, &event.data.key);
    if (result != LIB_BASE_KEYBOARD_EMITTED) return result;
    return sink(context, &event) ? LIB_BASE_KEYBOARD_EMITTED : LIB_BASE_KEYBOARD_REJECTED;
}
