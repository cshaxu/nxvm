#ifndef LIB_TEST_DISPLAY_INTERFACE_H
#define LIB_TEST_DISPLAY_INTERFACE_H

#include "lib/console-broker/console_interface.h"

void test_display_setup(void);
console_broker *test_display_monitor(lib_console *cooked);
void test_display_key(console_broker *broker, lib_u16 unit);
void test_display_frame(console_broker *broker);
void test_display_restored(void);
void test_display_shutdown(void);

#endif
