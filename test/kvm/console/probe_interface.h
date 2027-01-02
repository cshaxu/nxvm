#ifndef KVM_CONSOLE_TEST_PROBE_H
#define KVM_CONSOLE_TEST_PROBE_H

#include "kvm/base/component_interface.h"

extern lib_u32 kvm_console_test_frames, kvm_console_test_joined, kvm_console_test_key;
extern kvm_base_component_delivery kvm_console_test_delivery;
extern lib_status kvm_console_test_join_status;
void kvm_console_test_block(lib_bool blocked);

#endif
