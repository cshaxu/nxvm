#ifndef LIB_CONSOLE_BROKER_INTERFACE_H
#define LIB_CONSOLE_BROKER_INTERFACE_H

#include "lib/console/console_interface.h"

typedef struct lib_console_broker lib_console_broker;

/* The broker owns one process-native Console I/O path. The caller owns every
 * logical Console and remains the product-state owner. Event sinks read
 * only the payload selected by kind. Control events carry no payload. */
/* The initial Console sink must be ready before this call. It can receive
 * INPUT_RESET and ACTIVATED before *out_broker is published.
 * Failure leaves *out_broker NULL with safe cleanup complete. Unconfirmed
 * native reader exit terminates the process rather than returning a half object. */
lib_status lib_console_broker_create(lib_console *initial_console, lib_console_mode initial_mode,
    lib_console_broker **out_broker);
/* Replaces Current Console only when expected_current is still current. This
 * is a transaction assertion, not a host-side product-state query. */
lib_status lib_console_broker_replace(lib_console_broker *broker,
    lib_console *expected_current, lib_console *next_console,
    lib_console_mode next_mode);
/* Idempotently arms one cooked line only while expected_current remains the
 * Current Console in cooked mode. */
lib_status lib_console_broker_request_cooked_line(lib_console_broker *broker,
    lib_console *expected_current);
/* Quiesce the current cooked read without replacing its binding. Success
 * discards an unfinished line; *out_completed is true when no unfinished read
 * remains to cancel (including repeated cancellation after completion).
 * Call with an outstanding requested line: a completed event must be consumed.
 * No prompt/output policy is applied. Failure is terminal for this broker. */
lib_status lib_console_broker_cancel_cooked_line(lib_console_broker *broker,
    lib_console *expected_current, lib_bool *out_completed);
/* Stop all callers before destruction. Every normal return consumes the object. Cleanup errors are reported after
 * independent resources are released; unconfirmed reader exit cannot return. */
lib_status lib_console_broker_destroy(lib_console_broker *broker);

#endif
