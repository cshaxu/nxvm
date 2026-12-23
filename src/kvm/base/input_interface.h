#ifndef KVM_INPUT_INTERFACE_H
#define KVM_INPUT_INTERFACE_H

#include "kvm/types/event_interface.h"
#include "lib/base/input_adapter_interface.h"

base_keyboard_result kvm_keyboard_submit_record(base_keyboard_decoder *state,
    const base_keyboard_record *record, kvm_input_sink sink, void *context);

#endif
