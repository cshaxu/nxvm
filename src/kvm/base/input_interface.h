#ifndef KVM_BASE_INPUT_INTERFACE_H
#define KVM_BASE_INPUT_INTERFACE_H

#include "kvm/types/event_interface.h"
#include "lib/base/input_adapter_interface.h"

lib_base_keyboard_result kvm_base_keyboard_submit_record(lib_base_keyboard_decoder *state,
    const lib_base_keyboard_record *record, kvm_types_input_sink sink, void *context);

#endif
