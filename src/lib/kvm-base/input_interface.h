#ifndef KVM_INPUT_INTERFACE_H
#define KVM_INPUT_INTERFACE_H

#include "lib/kvm-types/event_interface.h"
#include "lib/kvm-base/hotkey_interface.h"
#include "lib/base/input_adapter_interface.h"

/* Neutral input delivery. held_keys is the same matcher used by sink; text
 * synthesis borrows that ledger rather than creating another held-key owner. */
lib_bool kvm_keyboard_submit_input(const kvm_hotkey_matcher *held_keys, const base_key_input *input,
    kvm_input_sink sink, void *context);

/* Internal native-leaf support: decode once in Base, then use the same neutral
 * entry. Translate Window characters only for UNMAPPED native transitions. */
base_keyboard_result kvm_keyboard_submit_record(base_keyboard_decoder *state,
    const kvm_hotkey_matcher *held_keys, const base_keyboard_record *record, kvm_input_sink sink,
    void *context);

#endif
