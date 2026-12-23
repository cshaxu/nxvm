#ifndef LIB_CONSOLE_BROKER_BACKEND_H
#define LIB_CONSOLE_BROKER_BACKEND_H

#include "lib/console-broker/console_interface.h"

typedef struct console_broker_backend console_broker_backend;

/* Compare the binding while holding the native output gate. */
static inline lib_bool console_broker_bound(lib_console *console, lib_u32 generation,
    lib_console *expected_console, lib_u32 expected_generation)
{
    return console == expected_console && generation == expected_generation;
}

/* Native reads can split a line arbitrarily. Keep draining to LF even
 * after rejection so the next request starts on a line boundary. */
typedef struct console_broker_line {
    lib_u16 units[LIB_CONSOLE_LINE_CAPACITY];
    lib_u32 count;
    lib_bool rejected;
} console_broker_line;

lib_bool console_broker_append_line(console_broker_line *line,
    const lib_u16 *units, lib_u32 count);
lib_status console_broker_finish_line(lib_console *console, lib_u32 generation,
    lib_console_event *event, lib_bool rejected);
lib_status console_broker_key(lib_console *console, lib_u32 generation,
    const lib_key_record *key);
lib_status console_broker_mouse(lib_console *console, lib_u32 generation,
    lib_console_raw_mouse mouse);
lib_status console_broker_control(lib_console *console, lib_u32 generation,
    lib_console_event_kind kind);
lib_status console_broker_reset(lib_console *console, lib_u32 generation);
void console_broker_redraw(lib_console *console, lib_u32 generation);
void console_broker_failure(lib_console *console, lib_u32 generation);

lib_status console_broker_backend_create(console_broker_backend **out_backend);
/* Deactivate must return before disposal, including failed activation cleanup.
 * Every returning deactivate has joined its reader; I/O errors do not retain
 * live readers. Disposal consumes the backend, reporting cleanup errors. */
lib_status console_broker_backend_destroy(console_broker_backend *backend);
/* Validate that the next binding can be activated without changing the
 * current Console's reader, mode, or output ownership.  Preparation never
 * creates a competing reader. */
lib_status console_broker_backend_prepare(console_broker_backend *backend,
    console_broker_mode mode);
lib_status console_broker_backend_activate(console_broker_backend *backend,
    lib_console *console, console_broker_mode mode, lib_u32 generation,
    lib_bool start_reader);
/* Cooked activation alone does not request a line. Each explicit request
 * arms one line; rollback restores only an unfinished retired request. */
lib_status console_broker_backend_request_cooked_line(
    console_broker_backend *backend);
lib_status console_broker_backend_cancel_cooked_line(console_broker_backend *backend,
    lib_bool *out_completed);
/* Retire and join the current reader before invalidating its binding or
 * activating another. Retirement failure is terminal: do not start next or
 * claim that old remains usable. The broker fails closed. */
lib_status console_broker_backend_deactivate(console_broker_backend *backend,
    lib_bool *out_cooked_request);
/* The broker holds this gate across an indivisible native takeover.  Bound
 * writers take the same gate and validate their logical Console/generation
 * after it opens, so an old write can never land on a new Current Console. */
void console_broker_backend_lock_output(console_broker_backend *backend);
void console_broker_backend_unlock_output(console_broker_backend *backend);
lib_status console_broker_backend_write_bound(void *context,
    lib_console *expected_console, lib_u32 expected_generation, const char *text,
    lib_size length);
lib_status console_broker_backend_write_text_frame_bound(void *context,
    lib_console *expected_console, lib_u32 expected_generation,
    const lib_console_text_frame *frame);

#endif
