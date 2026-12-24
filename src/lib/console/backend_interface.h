#ifndef LIB_CONSOLE_BACKEND_INTERFACE_H
#define LIB_CONSOLE_BACKEND_INTERFACE_H

#include "lib/console/console_interface.h"

typedef struct lib_console_backend lib_console_backend;

/* Compare the binding while holding the native output gate. */
static inline lib_bool lib_console_bound(lib_console *console, lib_u32 generation,
    lib_console *expected_console, lib_u32 expected_generation)
{
    return console == expected_console && generation == expected_generation;
}

lib_status lib_console_control(lib_console *console, lib_u32 generation,
    lib_console_event_kind kind);

lib_status lib_console_backend_create(lib_console_backend **out_backend);
/* Deactivate must return before disposal, including failed activation cleanup.
 * Every returning deactivate has joined its reader; I/O errors do not retain
 * live readers. Disposal consumes the backend, reporting cleanup errors. */
lib_status lib_console_backend_destroy(lib_console_backend *backend);
/* Validate that the next binding can be activated without changing the
 * current Console's reader, mode, or output ownership.  Preparation never
 * creates a competing reader. */
lib_status lib_console_backend_prepare(lib_console_backend *backend,
    lib_console_mode mode);
lib_status lib_console_backend_activate(lib_console_backend *backend,
    lib_console *console, lib_console_mode mode, lib_u32 generation,
    lib_bool start_reader);
/* Cooked activation alone does not request a line. Each explicit request
 * arms one line; rollback restores only an unfinished retired request. */
lib_status lib_console_backend_request_cooked_line(
    lib_console_backend *backend);
lib_status lib_console_backend_cancel_cooked_line(lib_console_backend *backend,
    lib_bool *out_completed);
/* Retire and join the current reader before invalidating its binding or
 * activating another. Retirement failure is terminal: do not start next or
 * claim that old remains usable. The broker fails closed. */
lib_status lib_console_backend_deactivate(lib_console_backend *backend,
    lib_bool *out_cooked_request);
/* The broker holds this gate across an indivisible native takeover.  Bound
 * writers take the same gate and validate their logical Console/generation
 * after it opens, so an old write can never land on a new Current Console. */
void lib_console_backend_lock_output(lib_console_backend *backend);
void lib_console_backend_unlock_output(lib_console_backend *backend);
lib_status lib_console_backend_write_bound(void *context,
    lib_console *expected_console, lib_u32 expected_generation, const char *text,
    lib_size length);
lib_status lib_console_backend_write_text_frame_bound(void *context,
    lib_console *expected_console, lib_u32 expected_generation,
    const lib_console_text_frame *frame);

#endif
