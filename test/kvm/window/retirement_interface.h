#ifndef KVM_WINDOW_TEST_RETIREMENT_INTERFACE_H
#define KVM_WINDOW_TEST_RETIREMENT_INTERFACE_H

#include "kvm/window/window_interface.h"

kvm_window *kvm_window_test_start(lib_i32 fault, kvm_base_frame_exchange *exchange);
void kvm_window_test_retire(kvm_window *window);
void kvm_window_test_closed(void);
void kvm_window_test_delayed_destroy(void);
void kvm_window_test_text_raster(void);

#endif
