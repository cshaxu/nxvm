#include "lib/types/atomic_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/console/win32/backend.h"
#include "lib/types/os_file_interface.h"
#include "lib/types/os_process_interface.h"
#include "lib/types/os_window_interface.h"

lib_status lib_console_backend_create(lib_console_backend **out_backend)
{
    lib_console_backend *backend;
    lib_status status;
    lib_win32_dword mode;
    *out_backend = LIB_NULL;
    backend = lib_allocate_zero(1u, sizeof(*backend));
    if (backend == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    status = lib_base_sync_mutex_create(&backend->output_lock);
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
    lib_base_sync_mutex_destroy(backend->output_lock);
    lib_release(backend);
    return status;
}

lib_status lib_console_backend_destroy(lib_console_backend *backend)
{
    lib_status status = LIB_STATUS_OK;
    if (backend == LIB_NULL) return LIB_STATUS_OK;
    /* Reader is already joined. Restore the original display before closing
     * the alternate buffer, including failure during initial raw activation. */
    if (backend->raw_output != LIB_NULL) {
        if (backend->output != backend->cooked_output) {
            status = lib_console_win32_select_output(backend, backend->cooked_output);
        }
        if (!lib_win32_close_handle(backend->raw_output) && status == LIB_STATUS_OK)
            status = LIB_STATUS_IO_ERROR;
    }
    if (backend->input != LIB_WIN32_INVALID_HANDLE_VALUE) {
        if (!lib_win32_close_handle(backend->input) && status == LIB_STATUS_OK)
            status = LIB_STATUS_IO_ERROR;
    }
    /* Selection can fail before output changes: close the owned cooked handle,
     * never the already closed raw alias in output. */
    if (backend->cooked_output != LIB_WIN32_INVALID_HANDLE_VALUE &&
        !lib_win32_close_handle(backend->cooked_output) && status == LIB_STATUS_OK)
        status = LIB_STATUS_IO_ERROR;
    lib_base_sync_mutex_destroy(backend->output_lock);
    lib_release(backend->cells);
    lib_release(backend);
    return status;
}

static lib_bool lib_console_win32_standard_modes(lib_win32_dword *input)
{
    lib_win32_dword output;
    return lib_win32_get_console_mode(lib_win32_get_std_handle(LIB_WIN32_STD_INPUT_HANDLE), input) &&
        lib_win32_get_console_mode(lib_win32_get_std_handle(LIB_WIN32_STD_OUTPUT_HANDLE), &output);
}

lib_bool lib_console_is_attached(void)
{
    lib_win32_dword input;
    return lib_console_win32_standard_modes(&input);
}

lib_bool lib_console_is_interactive_and_unshared(void)
{
    lib_win32_startup_info startup = {0};
    lib_win32_dword pid, input, error;
    lib_win32_get_startup_info_w(&startup);
    return lib_win32_get_console_window() &&
        !((startup.dwFlags & LIB_WIN32_STARTF_USESHOWWINDOW) && startup.wShowWindow == LIB_WIN32_SW_HIDE) &&
        lib_win32_get_console_process_list(&pid, 1) == 1 && pid == lib_win32_get_current_process_id() &&
        lib_console_win32_standard_modes(&input) && (input & LIB_WIN32_ENABLE_LINE_INPUT) &&
        lib_win32_get_console_mode(lib_win32_get_std_handle(LIB_WIN32_STD_ERROR_HANDLE), &error);
}

void lib_console_wait_line(void)
{
    lib_win32_wchar line[2];
    lib_win32_dword count;
    (void)lib_win32_read_console_w(lib_win32_get_std_handle(LIB_WIN32_STD_INPUT_HANDLE),
        line, 2, &count, LIB_NULL);
}

void lib_console_request_focus(void)
{
    lib_win32_hwnd window = lib_win32_get_console_window();
    if (window == LIB_NULL) return;
    if (lib_win32_is_iconic(window)) (void)lib_win32_show_window(window, LIB_WIN32_SW_RESTORE);
    (void)lib_win32_set_foreground_window(window);
    (void)lib_win32_set_active_window(window);
    (void)lib_win32_set_focus(window);
}

static lib_status lib_console_win32_prepare_output(lib_console_backend *backend,
    lib_console_mode mode)
{
    lib_win32_dword flags;
    if (mode != LIB_CONSOLE_RAW_EVENTS) return LIB_STATUS_OK;
    if (backend->raw_output == LIB_NULL) {
        lib_win32_handle output = lib_win32_create_console_screen_buffer(
            LIB_WIN32_GENERIC_READ | LIB_WIN32_GENERIC_WRITE,
            LIB_WIN32_FILE_SHARE_READ | LIB_WIN32_FILE_SHARE_WRITE, LIB_NULL,
            LIB_WIN32_CONSOLE_TEXTMODE_BUFFER, LIB_NULL);
        if (output == LIB_WIN32_INVALID_HANDLE_VALUE) return LIB_STATUS_IO_ERROR;
        backend->raw_output = output;
    }
    if (!lib_win32_get_console_mode(backend->raw_output, &flags) ||
        !lib_win32_set_console_mode(backend->raw_output, flags | LIB_WIN32_ENABLE_LVB_GRID_WORLDWIDE))
        return LIB_STATUS_IO_ERROR;
    return LIB_STATUS_OK;
}

lib_status lib_console_backend_prepare(lib_console_backend *backend,
    lib_console_mode mode)
{
    lib_win32_dword ignored;
    if (backend->input == LIB_WIN32_INVALID_HANDLE_VALUE ||
        backend->output == LIB_WIN32_INVALID_HANDLE_VALUE ||
        !lib_win32_get_console_mode(backend->input, &ignored)) return LIB_STATUS_IO_ERROR;
    return lib_console_win32_prepare_output(backend, mode);
}


lib_status lib_console_backend_activate(lib_console_backend *backend,
    lib_console *console, lib_console_mode mode, lib_u32 generation,
    lib_bool start_reader)
{
    lib_win32_dword configured;
    lib_win32_handle output;
    lib_status status;
    status = lib_console_win32_prepare_output(backend, mode);
    if (status != LIB_STATUS_OK) return status;
    output = mode == LIB_CONSOLE_RAW_EVENTS ? backend->raw_output : backend->cooked_output;
    configured = backend->original_mode;
    if (mode == LIB_CONSOLE_RAW_EVENTS)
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
    /* The broker's output gate covers selection and reader startup. A failed
     * activation is rolled back through this same path, not a second restore
     * implementation. Same-mode replacements leave the display untouched. */
    status = lib_console_win32_select_output(backend, output);
    if (status != LIB_STATUS_OK) return status;
    backend->stop_event = lib_win32_create_event_a(LIB_NULL, LIB_WIN32_TRUE, LIB_WIN32_FALSE, LIB_NULL);
    if (backend->stop_event == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    backend->console = console;
    backend->mode = mode;
    backend->generation = generation;
    lib_memory_set(backend->previous_palette, 0xff,
        sizeof(backend->previous_palette));
    lib_atomic_i32_initialize(&backend->redraw_pending, 0);
    backend->previous_columns = 0u;
    backend->previous_rows = 0u;
    if (start_reader) {
        if (lib_console_win32_start_reader(backend) != LIB_STATUS_OK) {
            lib_win32_close_handle(backend->stop_event);
            backend->stop_event = LIB_NULL;
            backend->console = LIB_NULL;
            return LIB_STATUS_NO_MEMORY;
        }
    }
    return LIB_STATUS_OK;
}

lib_status lib_console_backend_deactivate(lib_console_backend *backend,
    lib_bool *out_cooked_request)
{
    lib_status status;

    status = lib_console_win32_retire_reader(backend);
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
