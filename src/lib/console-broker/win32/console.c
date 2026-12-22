#include "lib/types/memory_interface.h"
#include "lib/console-broker/win32/backend.h"
#include "lib/types/win32/file_interface.h"
#include "lib/types/win32/window_interface.h"

lib_status console_broker_backend_create(console_broker_backend **out_backend)
{
    console_broker_backend *backend;
    lib_status status;
    lib_win32_dword mode;
    if (out_backend == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_backend = LIB_NULL;
    backend = lib_allocate_zero(1u, sizeof(*backend));
    if (backend == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    status = base_sync_mutex_create(&backend->output_lock);
    if (status == LIB_STATUS_OK) status = base_sync_mutex_create(&backend->transaction_lock);
    if (status != LIB_STATUS_OK) goto release;
    backend->input = lib_win32_create_file_a("CONIN$", LIB_WIN32_GENERIC_READ | LIB_WIN32_GENERIC_WRITE,
        LIB_WIN32_FILE_SHARE_READ | LIB_WIN32_FILE_SHARE_WRITE, LIB_NULL, LIB_WIN32_OPEN_EXISTING, 0, LIB_NULL);
    backend->output = lib_win32_create_file_a("CONOUT$", LIB_WIN32_GENERIC_READ | LIB_WIN32_GENERIC_WRITE,
        LIB_WIN32_FILE_SHARE_READ | LIB_WIN32_FILE_SHARE_WRITE, LIB_NULL, LIB_WIN32_OPEN_EXISTING, 0, LIB_NULL);
    if (backend->input == LIB_WIN32_INVALID_HANDLE_VALUE ||
        backend->output == LIB_WIN32_INVALID_HANDLE_VALUE ||
        !lib_win32_get_console_mode(backend->input, &mode)) {
        if (backend->input != LIB_WIN32_INVALID_HANDLE_VALUE) lib_win32_close_handle(backend->input);
        if (backend->output != LIB_WIN32_INVALID_HANDLE_VALUE) lib_win32_close_handle(backend->output);
        status = LIB_STATUS_UNSUPPORTED;
        goto release;
    }
    backend->original_mode = mode;
    backend->cooked_output = backend->output;
    backend->output_ready = LIB_TRUE;
    *out_backend = backend;
    return LIB_STATUS_OK;
release:
    base_sync_mutex_destroy(backend->transaction_lock);
    base_sync_mutex_destroy(backend->output_lock);
    lib_release(backend->cells);
    lib_release(backend);
    return status;
}

lib_status console_broker_backend_destroy(console_broker_backend *backend)
{
    lib_status status = LIB_STATUS_OK;
    if (backend == LIB_NULL) return LIB_STATUS_OK;
    /* Reader is already joined. Restore the original display before closing
     * the alternate buffer, including failure during initial raw activation. */
    if (backend->raw_output != LIB_NULL) {
        if (backend->output != backend->cooked_output) {
            status = console_broker_select_output(backend, backend->cooked_output);
        }
        if (!lib_win32_close_handle(backend->raw_output) && status == LIB_STATUS_OK)
            status = LIB_STATUS_IO_ERROR;
        backend->raw_output = LIB_NULL;
    }
    if (backend->input != LIB_WIN32_INVALID_HANDLE_VALUE) {
        if (!lib_win32_close_handle(backend->input) && status == LIB_STATUS_OK)
            status = LIB_STATUS_IO_ERROR;
        backend->input = LIB_WIN32_INVALID_HANDLE_VALUE;
    }
    /* Selection can fail before output changes: close the owned cooked handle,
     * never the already closed raw alias in output. */
    if (backend->cooked_output != LIB_WIN32_INVALID_HANDLE_VALUE &&
        !lib_win32_close_handle(backend->cooked_output) && status == LIB_STATUS_OK)
        status = LIB_STATUS_IO_ERROR;
    base_sync_mutex_destroy(backend->output_lock);
    base_sync_mutex_destroy(backend->transaction_lock);
    lib_release(backend->cells);
    lib_release(backend);
    return status;
}

/* The native raw Console is the input surface. This behavior
 * is coupled to successful raw activation rather than exposed as a product
 * API: the broker owns the one process Console handle and knows whether a
 * live raw reader exists.  Cooked activation intentionally does not make a
 * native foreground request. */
static void console_broker_activate_raw_input_surface(
    console_broker_backend *backend)
{
    lib_win32_hwnd window;

    if (backend == LIB_NULL ||
        backend->mode != CONSOLE_BROKER_RAW_EVENTS ||
        backend->console == LIB_NULL || backend->reader == LIB_NULL)
        return;
    window = lib_win32_get_console_window();
    if (window == LIB_NULL) return;
    if (lib_win32_is_iconic(window)) (void)lib_win32_show_window(window, LIB_WIN32_SW_RESTORE);
    (void)lib_win32_set_foreground_window(window);
    (void)lib_win32_set_active_window(window);
    (void)lib_win32_set_focus(window);
}

static lib_status console_broker_prepare_output(console_broker_backend *backend,
    console_broker_mode mode)
{
    if (mode == CONSOLE_BROKER_RAW_EVENTS && backend->raw_output == LIB_NULL) {
        lib_win32_handle output = lib_win32_create_console_screen_buffer(
            LIB_WIN32_GENERIC_READ | LIB_WIN32_GENERIC_WRITE,
            LIB_WIN32_FILE_SHARE_READ | LIB_WIN32_FILE_SHARE_WRITE, LIB_NULL,
            LIB_WIN32_CONSOLE_TEXTMODE_BUFFER, LIB_NULL);
        if (output == LIB_WIN32_INVALID_HANDLE_VALUE) return LIB_STATUS_IO_ERROR;
        backend->raw_output = output;
    }
    if (mode == CONSOLE_BROKER_RAW_EVENTS) {
        lib_win32_dword flags;
        if (!lib_win32_get_console_mode(backend->raw_output, &flags) ||
            !lib_win32_set_console_mode(backend->raw_output, flags | LIB_WIN32_ENABLE_LVB_GRID_WORLDWIDE))
            return LIB_STATUS_IO_ERROR;
    }
    return LIB_STATUS_OK;
}

lib_status console_broker_backend_prepare(console_broker_backend *backend,
    lib_console *console, console_broker_mode mode)
{
    lib_win32_dword ignored;
    if (backend == LIB_NULL || console == LIB_NULL ||
        (mode != CONSOLE_BROKER_RAW_EVENTS && mode != CONSOLE_BROKER_COOKED_LINES))
        return LIB_STATUS_INVALID_ARGUMENT;
    if (backend->input == LIB_WIN32_INVALID_HANDLE_VALUE ||
        backend->output == LIB_WIN32_INVALID_HANDLE_VALUE ||
        !lib_win32_get_console_mode(backend->input, &ignored)) return LIB_STATUS_IO_ERROR;
    return console_broker_prepare_output(backend, mode);
}


lib_status console_broker_backend_activate(console_broker_backend *backend,
    lib_console *console, console_broker_mode mode, lib_u32 generation,
    lib_bool restore_cooked_request)
{
    lib_win32_dword configured;
    lib_win32_handle output;
    lib_status status;
    if (backend == LIB_NULL || console == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    status = console_broker_prepare_output(backend, mode);
    if (status != LIB_STATUS_OK) return status;
    output = mode == CONSOLE_BROKER_RAW_EVENTS ? backend->raw_output : backend->cooked_output;
    configured = backend->original_mode;
    if (mode == CONSOLE_BROKER_RAW_EVENTS)
        /* ReadConsoleInput consumes classic INPUT_RECORD values.  A parent
         * Windows Terminal may have enabled VT input; retaining that flag
         * converts keyboard input into byte sequences for ReadConsole/ReadFile
         * instead, leaving this raw reader with no KEY_EVENT records. */
        configured = (configured & ~(LIB_WIN32_ENABLE_ECHO_INPUT | LIB_WIN32_ENABLE_LINE_INPUT |
            LIB_WIN32_ENABLE_PROCESSED_INPUT | LIB_WIN32_ENABLE_QUICK_EDIT_MODE |
            LIB_WIN32_ENABLE_VIRTUAL_TERMINAL_INPUT)) |
            LIB_WIN32_ENABLE_MOUSE_INPUT | LIB_WIN32_ENABLE_WINDOW_INPUT |
            LIB_WIN32_ENABLE_EXTENDED_FLAGS;
    else configured |= LIB_WIN32_ENABLE_ECHO_INPUT | LIB_WIN32_ENABLE_LINE_INPUT | LIB_WIN32_ENABLE_PROCESSED_INPUT;
    if (!lib_win32_set_console_mode(backend->input, configured)) return LIB_STATUS_IO_ERROR;
    /* A Current-Console cutover has one ownership boundary regardless of
     * input mode.  Records already buffered before it belong to neither the
     * old nor the newly activated logical Console, so discard them before
     * starting the new reader. */
    if (!lib_win32_flush_console_input_buffer(backend->input))
        return LIB_STATUS_IO_ERROR;
    lib_memory_set(&backend->keyboard, 0, sizeof(backend->keyboard));
    /* The broker's output gate covers selection and reader startup. A failed
     * activation is rolled back through this same path, not a second restore
     * implementation. Same-mode replacements leave the display untouched. */
    status = console_broker_select_output(backend, output);
    if (status != LIB_STATUS_OK) return status;
    backend->stop_event = lib_win32_create_event_a(LIB_NULL, LIB_WIN32_TRUE, LIB_WIN32_FALSE, LIB_NULL);
    if (backend->stop_event == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    backend->console = console;
    backend->mode = mode;
    backend->generation = generation;
    lib_memory_set(backend->previous_palette, 0xff,
        sizeof(backend->previous_palette));
    backend->previous_columns = 0u;
    backend->previous_rows = 0u;
    backend->coverage_rows = 0u;
    backend->coverage_columns = 0u;
    /* Normal cooked activation is not a line request. Rollback alone may
     * restore the unfinished request captured after the old reader joined. */
    if (mode == CONSOLE_BROKER_RAW_EVENTS || restore_cooked_request) {
        if (console_broker_start_reader(backend) != LIB_STATUS_OK) {
            lib_win32_close_handle(backend->stop_event);
            backend->stop_event = LIB_NULL;
            backend->console = LIB_NULL;
            return LIB_STATUS_NO_MEMORY;
        }
        console_broker_activate_raw_input_surface(backend);
    }
    return LIB_STATUS_OK;
}

lib_status console_broker_backend_deactivate(console_broker_backend *backend,
    lib_bool *out_cooked_request)
{
    lib_status status;

    if (backend == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    status = console_broker_retire_reader(backend);
    /* The retired reader was the sole owner of input.  Discard its cancelled
       read fragment and any synthetic wake before a replacement reader can
       claim the Console. */
    if (!lib_win32_flush_console_input_buffer(backend->input) && status == LIB_STATUS_OK)
        status = LIB_STATUS_IO_ERROR;
    /* A completed line clears pending before delivery; cancelled reads retain
     * it until this join. Never snapshot it while the reader can still finish. */
    if (out_cooked_request != LIB_NULL)
        *out_cooked_request = backend->cooked_line_pending != 0;
    lib_win32_interlocked_exchange(&backend->cooked_line_pending, 0);
    if (backend->stop_event != LIB_NULL && !lib_win32_close_handle(backend->stop_event) &&
        status == LIB_STATUS_OK) status = LIB_STATUS_IO_ERROR;
    backend->stop_event = LIB_NULL;
    backend->console = LIB_NULL;
    backend->generation = 0u;
    if (!lib_win32_set_console_mode(backend->input, backend->original_mode) &&
        status == LIB_STATUS_OK) status = LIB_STATUS_IO_ERROR;
    return status;
}

void console_broker_backend_lock_transaction(console_broker_backend *backend)
{ base_sync_mutex_lock(backend->transaction_lock); }
void console_broker_backend_unlock_transaction(console_broker_backend *backend)
{ base_sync_mutex_unlock(backend->transaction_lock); }
