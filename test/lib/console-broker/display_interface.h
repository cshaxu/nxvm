#ifndef LIB_CONSOLE_BROKER_TEST_DISPLAY_INTERFACE_H
#define LIB_CONSOLE_BROKER_TEST_DISPLAY_INTERFACE_H

#include "lib/console-broker/console_interface.h"

void lib_console_broker_test_display_setup(void);
lib_console_broker *lib_console_broker_test_display_monitor(lib_console *cooked);
void lib_console_broker_test_display_key(lib_console_broker *broker, lib_u16 unit);
void lib_console_broker_test_display_frame(lib_console_broker *broker);
void lib_console_broker_test_display_restored(void);
void lib_console_test_display_shutdown(void);

#endif
