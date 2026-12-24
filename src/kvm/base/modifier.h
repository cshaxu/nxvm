#ifndef KVM_BASE_MODIFIER_H
#define KVM_BASE_MODIFIER_H

#include "lib/types/input_interface.h"

static inline lib_u8 kvm_base_hotkey_modifier_bit(lib_key key)
{
    if (key == LIB_KEY_CONTROL) return LIB_KEY_MODIFIER_CONTROL;
    if (key == LIB_KEY_ALT) return LIB_KEY_MODIFIER_ALT;
    if (key == LIB_KEY_SHIFT) return LIB_KEY_MODIFIER_SHIFT;
    return 0u;
}

#endif
