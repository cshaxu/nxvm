#include "../output_gate_interface.h"

static void (*lib_console_win32_test_enter_gate)(lib_base_sync_mutex *);
#define lib_base_sync_mutex_lock lib_console_win32_test_enter_gate
#include "lib/console/win32/output.c"
#include "lib/console/win32/console.c"
#undef lib_base_sync_mutex_lock

lib_console_backend *lib_console_test_output_gate(lib_base_sync_mutex *gate, void (*enter)(lib_base_sync_mutex *))
{
    static lib_console_backend backend;
    backend.output_lock = gate;
    lib_console_win32_test_enter_gate = enter;
    return &backend;
}
