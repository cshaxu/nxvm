#ifndef LIB_TEST_OUTPUT_GATE_INTERFACE_H
#define LIB_TEST_OUTPUT_GATE_INTERFACE_H

#include "lib/base/sync_interface.h"
#include "lib/console/backend_interface.h"

lib_console_backend *test_output_gate(base_sync_mutex *gate, void (*enter)(base_sync_mutex *));

#endif
