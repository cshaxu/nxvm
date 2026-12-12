#ifndef TEST_EMULATOR_SETUP_CONSOLE_PROCESS_H
#define TEST_EMULATOR_SETUP_CONSOLE_PROCESS_H
#include "lib/types/types_interface.h"
#include <windows.h>

typedef struct emulator_console_child {
    PROCESS_INFORMATION process;
    HANDLE input;
    HANDLE output;
    HANDLE saved_streams[3];
} emulator_console_child;

/* A successful open owns the attached Console until close, including
 * the current output handle if a presenter changes screen buffers. */
lib_bool emulator_console_open(emulator_console_child *child,
    const char *executable, const char *directory);
lib_bool emulator_console_close(emulator_console_child *child);

lib_i32 emulator_console_process_run(const char *executable,
    const char *session_directory,
    const char *const *commands, const char *const *markers,
    lib_size command_count);

#endif
