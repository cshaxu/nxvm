#ifndef LIB_CONSOLE_TEST_OUTPUT_GATE_INTERFACE_H
#define LIB_CONSOLE_TEST_OUTPUT_GATE_INTERFACE_H

#include "lib/base/sync_interface.h"
#include "lib/console/backend_interface.h"

lib_console_backend *lib_console_test_output_gate(lib_base_sync_mutex *gate, void (*enter)(lib_base_sync_mutex *));

#endif
