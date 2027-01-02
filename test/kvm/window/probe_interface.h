#ifndef KVM_WINDOW_TEST_PROBE_H
#define KVM_WINDOW_TEST_PROBE_H

#include "kvm/window/window_interface.h"

typedef struct kvm_window_test_probe_state {
    lib_status start_status, join_status;
    kvm_base_component_delivery delivery;
    lib_bool initial_frozen, keep_mouse_capture_on_unfocus, emit_on_start;
    kvm_types_window_content_policy content_policy;
    lib_u32 freezes, unfreezes, key;
    lib_u64 identity;
    lib_bool fullscreen;
    lib_u32 toggles, frames, joined;
} kvm_window_test_probe_state;

extern kvm_window_test_probe_state kvm_window_test_probe;
void kvm_window_test_block(lib_bool blocked);
void kvm_window_test_close_queue(void);
void kvm_window_test_viewport(kvm_types_window_viewport viewport);
void kvm_window_test_fill_queue(void);

#endif
