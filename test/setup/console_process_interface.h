#ifndef TEST_SETUP_CONSOLE_PROCESS_H
#define TEST_SETUP_CONSOLE_PROCESS_H
#include "lib/types/scalar_interface.h"
#include <windows.h>

typedef struct test_console_child {
    PROCESS_INFORMATION process;
    HANDLE input;
    HANDLE output;
    HANDLE saved_streams[3];
} test_console_child;

/* A successful open owns the attached Console until close, including
 * the current output handle if a presenter changes screen buffers. */
lib_bool test_console_open(test_console_child *child,
    const char *executable, const char *directory);
lib_bool test_console_close(test_console_child *child);

lib_bool test_console_process_run(const char *executable,
    const char *session_directory,
    const char *const *commands, const char *const *markers,
    lib_size command_count);

#endif
