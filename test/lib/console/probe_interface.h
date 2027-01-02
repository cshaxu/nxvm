#ifndef LIB_CONSOLE_TEST_PROBE_H
#define LIB_CONSOLE_TEST_PROBE_H

#include "lib/console/console_interface.h"

typedef struct lib_console_test_probe_state {
    char text[1100];
    lib_size used;
    lib_status status, create_status, destroy_status;
    lib_u32 focuses, destroys;
    lib_bool completed;
} lib_console_test_probe_state;

extern lib_console_test_probe_state lib_console_test_probe;
void lib_console_test_send(lib_console_event event);
void lib_console_test_fail_next_create(void);
lib_bool lib_console_test_detached(lib_console *console);

#endif
