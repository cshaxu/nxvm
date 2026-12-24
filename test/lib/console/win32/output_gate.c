#include "../output_gate_interface.h"

static void (*enter_gate)(base_sync_mutex *);
#define base_sync_mutex_lock enter_gate
#include "lib/console/win32/output.c"
#include "lib/console/win32/console.c"
#undef base_sync_mutex_lock

lib_console_backend *test_output_gate(base_sync_mutex *gate, void (*enter)(base_sync_mutex *))
{
    static lib_console_backend backend;
    backend.output_lock = gate;
    enter_gate = enter;
    return &backend;
}
