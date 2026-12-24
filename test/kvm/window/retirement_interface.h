#ifndef KVM_TEST_WINDOW_RETIREMENT_INTERFACE_H
#define KVM_TEST_WINDOW_RETIREMENT_INTERFACE_H

#include "kvm/window/window_interface.h"

kvm_window *test_window_start(lib_i32 fault, kvm_frame_exchange *exchange);
void test_window_retire(kvm_window *window);
void test_window_closed(void);
void test_delayed_destroy(void);
void test_window_text_raster(void);

#endif
