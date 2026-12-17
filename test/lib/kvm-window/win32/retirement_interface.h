#ifndef LIB_TEST_RETIREMENT_INTERFACE_H
#define LIB_TEST_RETIREMENT_INTERFACE_H

#include "lib/kvm-window/window_interface.h"

kvm_window *test_window_start(lib_i32 fault, kvm_frame_exchange *exchange);
void test_window_retire(kvm_window *window);
void test_window_closed(void);
void test_delayed_destroy(void);

#endif
