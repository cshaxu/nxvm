#ifndef LIB_CONSOLE_TEST_READER_PROBE_H
#define LIB_CONSOLE_TEST_READER_PROBE_H

#include "lib/types/test_interface.h"
#include "lib/console/backend_interface.h"
#include "lib/base/sync_interface.h"

struct lib_console_backend {
    lib_console *active;
    lib_console_mode mode;
    lib_u32 generation;
    lib_bool cooked_request;
};

static lib_i32 lib_console_test_reader_fail_next_activation;
static lib_i32 lib_console_test_reader_fail_next_prepare;
static lib_i32 lib_console_test_reader_fail_next_retirement;
static lib_i32 lib_console_test_reader_prepare_saw_active;
static lib_bool lib_console_test_reader_fail_cancel;
static lib_u32 lib_console_test_reader_deactivations, lib_console_test_reader_disposals;
static lib_u32 lib_console_test_reader_input_resets, lib_console_test_reader_retirement_resets, lib_console_test_reader_activation_attempts;
static lib_console *lib_console_test_reader_reset_console;
static lib_u32 lib_console_test_reader_reset_generation;
static lib_console_backend *lib_console_test_reader_backend;
static lib_base_sync_event *lib_console_test_reader_delivered, *lib_console_test_reader_retiring;

lib_status lib_console_backend_create(lib_console_backend **out_backend)
{
    static lib_console_backend backend;
    backend.active = LIB_NULL;
    lib_console_test_reader_backend = &backend;
    *out_backend = &backend;
    return LIB_STATUS_OK;
}

lib_status lib_console_backend_destroy(lib_console_backend *backend)
{
    lib_test_assert(backend->active==LIB_NULL);
    ++lib_console_test_reader_disposals;
    return LIB_STATUS_OK;
}

lib_status lib_console_backend_prepare(lib_console_backend *backend,
    lib_console_mode mode)
{
    if (backend != LIB_NULL && backend->active != LIB_NULL)
        lib_console_test_reader_prepare_saw_active = 1;
    if (lib_console_test_reader_fail_next_prepare) {
        lib_console_test_reader_fail_next_prepare = 0;
        return LIB_STATUS_IO_ERROR;
    }
    return backend == LIB_NULL ||
        (mode != LIB_CONSOLE_RAW_EVENTS && mode != LIB_CONSOLE_COOKED_LINES) ?
        LIB_STATUS_INVALID_ARGUMENT : LIB_STATUS_OK;
}

lib_status lib_console_backend_activate(lib_console_backend *backend,
    lib_console *console, lib_console_mode mode, lib_u32 generation,
    lib_bool start_reader)
{
    lib_test_assert(lib_console_test_reader_reset_console == console && lib_console_test_reader_reset_generation == generation);
    ++lib_console_test_reader_activation_attempts;
    lib_test_assert(lib_console_test_reader_input_resets + lib_console_test_reader_retirement_resets >= lib_console_test_reader_activation_attempts);
    if (lib_console_test_reader_fail_next_activation > 0) {
        --lib_console_test_reader_fail_next_activation;
        return LIB_STATUS_IO_ERROR;
    }
    backend->active = console;
    backend->mode = mode;
    backend->generation = generation;
    if (mode == LIB_CONSOLE_RAW_EVENTS) lib_test_assert(start_reader);
    backend->cooked_request = mode == LIB_CONSOLE_COOKED_LINES && start_reader;
    return LIB_STATUS_OK;
}

lib_status lib_console_backend_deactivate(lib_console_backend *backend,
    lib_bool *out_cooked_request)
{
    ++lib_console_test_reader_deactivations;
    if (lib_console_test_reader_fail_next_retirement) {
        lib_console_test_reader_fail_next_retirement = 0;
        backend->active = LIB_NULL;
        return LIB_STATUS_IO_ERROR;
    }
    if (lib_console_test_reader_delivered) {
        lib_base_sync_event_signal(lib_console_test_reader_retiring);
        lib_test_assert(lib_base_sync_event_wait(lib_console_test_reader_delivered, 5000) == LIB_BASE_SYNC_WAIT_SIGNALED);
    }
    backend->active = LIB_NULL;
    if (out_cooked_request) *out_cooked_request = backend->cooked_request;
    backend->cooked_request = LIB_FALSE;
    return LIB_STATUS_OK;
}

lib_status lib_console_backend_request_cooked_line(
    lib_console_backend *backend)
{
    if (backend == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    backend->cooked_request = LIB_TRUE;
    return LIB_STATUS_OK;
}

void lib_console_backend_lock_output(lib_console_backend *backend)
{ (void)backend; }
lib_status lib_console_backend_cancel_cooked_line(lib_console_backend *backend,
    lib_bool *out_completed)
{
    if (lib_console_test_reader_fail_cancel) return LIB_STATUS_IO_ERROR;
    *out_completed = !backend->cooked_request;
    backend->cooked_request = LIB_FALSE;
    return LIB_STATUS_OK;
}
void lib_console_backend_unlock_output(lib_console_backend *backend)
{ (void)backend; }
lib_status lib_console_backend_write_bound(void *context,
    lib_console *expected_console, lib_u32 expected_generation, const char *text,
    lib_size length)
{
    lib_console_backend *backend = context;
    (void)text;
    lib_test_assert(length != 0u);
    return lib_console_bound(backend->active, backend->generation,
        expected_console, expected_generation) ? LIB_STATUS_OK : LIB_STATUS_INVALID_STATE;
}

lib_status lib_console_backend_write_text_frame_bound(void *context,
    lib_console *expected_console, lib_u32 expected_generation,
    const lib_console_text_frame *frame)
{
    lib_console_backend *backend = context;
    lib_test_assert(frame != LIB_NULL);
    return lib_console_bound(backend->active, backend->generation,
        expected_console, expected_generation) ? LIB_STATUS_OK : LIB_STATUS_INVALID_STATE;
}

static lib_status lib_console_test_reader_tracked_control(lib_console *console, lib_u32 generation, lib_console_event_kind kind)
{
    if (kind == LIB_CONSOLE_EVENT_INPUT_RESET) {
        lib_test_assert(lib_console_test_reader_backend->active == LIB_NULL); /* Old reader already quiesced. */
        lib_console_test_reader_reset_console = console;
        lib_console_test_reader_reset_generation = generation;
        if (lib_console_test_reader_backend->generation != 0u && generation == lib_console_test_reader_backend->generation)
            ++lib_console_test_reader_retirement_resets;
        else ++lib_console_test_reader_input_resets;
    }
    return lib_console_control(console, generation, kind);
}
#define lib_console_control lib_console_test_reader_tracked_control

#endif
