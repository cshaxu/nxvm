#ifndef KVM_BASE_MODIFIER_H
#define KVM_BASE_MODIFIER_H

#include "lib/base/input_interface.h"

static inline lib_u8 kvm_hotkey_modifier_bit(base_key key)
{
    if (key == BASE_KEY_CONTROL) return BASE_KEY_MODIFIER_CONTROL;
    if (key == BASE_KEY_ALT) return BASE_KEY_MODIFIER_ALT;
    if (key == BASE_KEY_SHIFT) return BASE_KEY_MODIFIER_SHIFT;
    return 0u;
}

#endif
