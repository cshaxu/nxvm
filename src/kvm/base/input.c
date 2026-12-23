#include "kvm/base/input_interface.h"

base_keyboard_result kvm_keyboard_submit_record(base_keyboard_decoder *state,
    const base_keyboard_record *record, kvm_input_sink sink, void *context)
{
    kvm_input_event event = { .type = KVM_EVENT_KEY };
    if (sink == LIB_NULL) return BASE_KEYBOARD_REJECTED;
    base_keyboard_result result = base_keyboard_decode(state, record, &event.data.key);
    if (result != BASE_KEYBOARD_EMITTED) return result;
    return sink(context, &event) ? BASE_KEYBOARD_EMITTED : BASE_KEYBOARD_REJECTED;
}
