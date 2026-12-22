#include "lib/types/types_interface.h"
#include "lib/types/win32/file_interface.h"
#include "lib/types/win32/input_interface.h"
#include "lib/types/win32/scalar_interface.h"
#include "lib/types/win32/sync_interface.h"
#include "lib/types/win32/window_interface.h"
#include "lib/console/binding_interface.h"
#include "lib/console-broker/console_backend.h"
#include "lib/base/sync_interface.h"
#include "lib/base/input_adapter_interface.h"

#include "lib/types/win32/console_interface.h"
#include "lib/types/win32/text_interface.h"

struct console_broker_backend {
    lib_win32_handle input;
    lib_win32_handle output;
    /* Stream output retains its native cells, scrollback and cursor while
     * frame output uses a separate screen buffer. Only output is active. */
    lib_win32_handle cooked_output;
    lib_win32_handle raw_output;
    lib_win32_console_screen_buffer_infoex cooked_display;
    lib_win32_console_screen_buffer_infoex raw_display;
    lib_bool output_ready;
    lib_win32_handle stop_event;
    lib_win32_handle reader;
    /* Written by reader, observed only after its completion. */
    lib_status reader_status;
    /* A cooked reader owns exactly one native line.  It clears this before
     * delivering that line, so host can safely rearm after the app consumes
     * it without confusing an in-flight line with a thread that is merely
     * returning from its callback. */
    volatile lib_win32_long cooked_line_pending;
    base_sync_mutex *output_lock;
    base_sync_mutex *transaction_lock;
    lib_win32_dword original_mode;
    lib_console *console;
    console_broker_mode mode;
    lib_u32 generation;
    base_keyboard_decoder keyboard;
    lib_u32 previous_palette[16u];
    lib_u16 previous_columns;
    lib_u16 previous_rows;
    lib_u16 coverage_rows;
    lib_u16 coverage_columns;
    lib_win32_char_info *cells;
    lib_size cell_count;
};

/* This is a liveness boundary, not an input debounce or product timer.
 * Normal cancellation completes immediately.  If the native Console does not
 * retire its sole reader in this interval, host I/O is no longer trustworthy
 * and the broker fails closed instead of hanging the control thread. */
#define CONSOLE_BROKER_READER_RETIRE_TIMEOUT_MS 2000u

static lib_win32_colorref console_broker_colorref_from_rgb(lib_u32 rgb)
{
    return lib_win32_rgb((rgb >> 16u) & 0xffu, (rgb >> 8u) & 0xffu, rgb & 0xffu);
}

static lib_bool console_broker_fit_viewport(lib_win32_small_rect *viewport,
    const lib_win32_small_rect *target, lib_win32_coord buffer,
    lib_win32_coord maximum)
{
    lib_i32 width, height;

    *viewport = *target;
    width = viewport->Right - viewport->Left + 1;
    height = viewport->Bottom - viewport->Top + 1;
    if (width > maximum.X) width = maximum.X;
    if (height > maximum.Y) height = maximum.Y;
    if (width <= 0 || height <= 0 || buffer.X < width || buffer.Y < height)
        return LIB_FALSE;
    if (viewport->Left < 0) viewport->Left = 0;
    if (viewport->Top < 0) viewport->Top = 0;
    if (viewport->Left + width > buffer.X) viewport->Left = buffer.X - width;
    if (viewport->Top + height > buffer.Y) viewport->Top = buffer.Y - height;
    viewport->Right = viewport->Left + width - 1;
    viewport->Bottom = viewport->Top + height - 1;
    return LIB_TRUE;
}

/* Screen-buffer metadata does not reliably restore the visible rectangle on
 * every Console host. Apply that metadata first, then restore the saved,
 * inclusive cell rectangle through its dedicated native operation. The
 * backing buffer is independent from the visible viewport: a narrow desktop
 * may be unable to expose all of an otherwise valid saved buffer. */
static lib_status console_broker_apply_display(lib_win32_handle output,
    const lib_win32_console_screen_buffer_infoex *source, lib_bool restore_cursor)
{
    lib_win32_console_screen_buffer_infoex display = *source;
    lib_win32_console_screen_buffer_info current;
    lib_win32_small_rect temporary, viewport;

    if (!lib_win32_get_console_screen_buffer_info(output, &current) ||
        !console_broker_fit_viewport(&temporary, &source->srWindow,
            display.dwSize, current.dwMaximumWindowSize)) return LIB_STATUS_IO_ERROR;
    display.srWindow = temporary;
    /* This metadata setter takes exclusive right/bottom endpoints. */
    ++display.srWindow.Right;
    ++display.srWindow.Bottom;
    /* This optional extended metadata operation is the only palette-specific
     * capability boundary. A caller may retain text output when it is absent. */
    if (!lib_win32_set_console_screen_buffer_info_ex(output, &display))
        return LIB_STATUS_UNSUPPORTED;
    /* A handoff cannot recover discarded cells by regrowing its buffer. */
    if (restore_cursor &&
        (!lib_win32_get_console_screen_buffer_info(output, &current) ||
         current.dwSize.X != source->dwSize.X || current.dwSize.Y != source->dwSize.Y))
        return LIB_STATUS_IO_ERROR;
    /* The extended metadata setter does not establish the cooked reader's
     * echo cursor on every Console host. Restore the saved surface cursor
     * explicitly before restoring its viewport: moving it can scroll that
     * viewport. Palette updates retain their current cursor. */
    if (restore_cursor && !lib_win32_set_console_cursor_position(output,
            source->dwCursorPosition)) return LIB_STATUS_IO_ERROR;
    /* The temporary rectangle only made metadata legal. Rebuild the final
     * rectangle from the saved target after cursor movement and the new
     * backing buffer are active. */
    if (!lib_win32_get_console_screen_buffer_info(output, &current) ||
        !console_broker_fit_viewport(&viewport, &source->srWindow,
            current.dwSize, current.dwMaximumWindowSize) ||
        !lib_win32_set_console_window_info(output, LIB_WIN32_TRUE, &viewport))
        return LIB_STATUS_IO_ERROR;
    /* Some hosts couple viewport and buffer size. A screen handoff must not
     * report restoration after that final operation silently changed capacity.
     * Palette-only writes instead establish their text extent below. */
    if (restore_cursor &&
        (!lib_win32_get_console_screen_buffer_info(output, &current) ||
         current.dwSize.X != source->dwSize.X || current.dwSize.Y != source->dwSize.Y))
        return LIB_STATUS_IO_ERROR;
    return LIB_STATUS_OK;
}

static lib_bool console_broker_ensure_text_surface(console_broker_backend *backend,
    lib_u32 columns, lib_u32 rows)
{
    lib_win32_handle output = backend->output;
    lib_win32_console_screen_buffer_info info;
    lib_win32_coord required;

    if (output == LIB_NULL || output == LIB_WIN32_INVALID_HANDLE_VALUE ||
        !lib_win32_get_console_screen_buffer_info(output, &info)) return LIB_FALSE;
    required.X = info.dwSize.X < (lib_win32_short)columns ?
        (lib_win32_short)columns : info.dwSize.X;
    required.Y = info.dwSize.Y < (lib_win32_short)rows ?
        (lib_win32_short)rows : info.dwSize.Y;
    /* A host may shrink backing storage between frames without making the
     * next frame itself need growth. The cache is invalid, but only rows that
     * still exist can remain part of the next frame's clearing coverage. */
    if (backend->coverage_rows > (lib_u16)info.dwSize.Y) {
        backend->previous_columns = backend->previous_rows = 0u;
        backend->coverage_rows = (lib_u16)info.dwSize.Y;
    }
    if (backend->coverage_columns > (lib_u16)info.dwSize.X) {
        backend->previous_columns = backend->previous_rows = 0u;
        backend->coverage_columns = (lib_u16)info.dwSize.X;
    }
    /* Frame storage is independent of the host's visible window. Preserve its
     * font and scroll position, including when the whole frame cannot fit. */
    if (required.X != info.dwSize.X || required.Y != info.dwSize.Y) {
        /* Surface geometry changed, so no completed-frame cache is valid. */
        backend->previous_columns = backend->previous_rows = 0u;
        if (!lib_win32_set_console_screen_buffer_size(output, required)) return LIB_FALSE;
    }
    return lib_win32_get_console_screen_buffer_info(output, &info) &&
        info.dwSize.X >= required.X && info.dwSize.Y >= required.Y;
}

static lib_u8 console_broker_modifiers(lib_win32_dword state)
{
    lib_u8 modifiers = 0u;
    if ((state & (LIB_WIN32_LEFT_CTRL_PRESSED | LIB_WIN32_RIGHT_CTRL_PRESSED)) != 0u)
        modifiers |= BASE_KEY_MODIFIER_CONTROL;
    if ((state & (LIB_WIN32_LEFT_ALT_PRESSED | LIB_WIN32_RIGHT_ALT_PRESSED)) != 0u)
        modifiers |= BASE_KEY_MODIFIER_ALT;
    if ((state & LIB_WIN32_SHIFT_PRESSED) != 0u)
        modifiers |= BASE_KEY_MODIFIER_SHIFT;
    return modifiers;
}

static lib_status console_broker_emit_key(console_broker_backend *backend,
    const lib_win32_key_event_record *key)
{
    lib_console_event event = { 0 };
    event.kind = LIB_CONSOLE_EVENT_RAW_KEY;
    event.binding_generation = backend->generation;
    base_keyboard_record record = {
        BASE_KEYBOARD_COMBINED, key->wVirtualScanCode, key->wVirtualKeyCode,
        key->uChar.UnicodeChar,
        (key->dwControlKeyState & LIB_WIN32_ENHANCED_KEY) != 0u ? BASE_KEY_FLAG_EXTENDED : 0u,
        console_broker_modifiers(key->dwControlKeyState),
        key->bKeyDown ? LIB_TRUE : LIB_FALSE, key->wRepeatCount };
    if (base_keyboard_decode(&backend->keyboard, &record, &event.value.raw_key) !=
            BASE_KEYBOARD_ACCEPTED ||
        (event.value.raw_key.key == 0u && event.value.raw_key.scalar == 0u))
        return LIB_STATUS_OK;
    return lib_console_deliver_event(backend->console, &event);
}

static lib_status console_broker_emit_mouse(console_broker_backend *backend,
    const lib_win32_mouse_event_record *mouse)
{
    lib_console_event event = { 0 };
    event.kind = LIB_CONSOLE_EVENT_RAW_MOUSE;
    event.binding_generation = backend->generation;
    event.value.raw_mouse.column = mouse->dwMousePosition.X;
    event.value.raw_mouse.row = mouse->dwMousePosition.Y;
    event.value.raw_mouse.buttons =
        ((mouse->dwButtonState & LIB_WIN32_FROM_LEFT_1ST_BUTTON_PRESSED) != 0u ? BASE_MOUSE_BUTTON_LEFT : 0u) |
        ((mouse->dwButtonState & LIB_WIN32_RIGHTMOST_BUTTON_PRESSED) != 0u ? BASE_MOUSE_BUTTON_RIGHT : 0u);
    return lib_console_deliver_event(backend->console, &event);
}

static lib_status console_broker_emit_input_reset(console_broker_backend *backend)
{
    lib_memory_set(&backend->keyboard, 0, sizeof(backend->keyboard));
    lib_console_event event = { .kind = LIB_CONSOLE_EVENT_INPUT_RESET };
    event.binding_generation = backend->generation;
    return lib_console_deliver_event(backend->console, &event);
}

static void console_broker_reader_failed(console_broker_backend *backend)
{
    lib_console_event event = { 0 };
    if (lib_win32_wait_for_single_object(backend->stop_event, 0u) == LIB_WIN32_WAIT_OBJECT_0)
        return;
    backend->reader_status = LIB_STATUS_IO_ERROR;
    event.kind = LIB_CONSOLE_EVENT_IO_FAILURE;
    event.binding_generation = backend->generation;
    /* Last notification attempt. A broken event gate cannot notify itself;
     * reader_status also makes subsequent rearm/retirement return the fault. */
    (void)lib_console_deliver_event(backend->console, &event);
}

static lib_win32_dword LIB_WIN32_WINAPI console_broker_reader(void *context)
{
    console_broker_backend *backend = (console_broker_backend *)context;
    if (backend->mode == CONSOLE_BROKER_COOKED_LINES) {
        lib_win32_wchar text[LIB_CONSOLE_LINE_CAPACITY];
        lib_win32_wchar line[LIB_CONSOLE_LINE_CAPACITY];
        lib_u32 used = 0u;
        lib_console_event event = { 0 };
        lib_bool overflow = LIB_FALSE, complete = LIB_FALSE;
        /* ReadConsole may return a buffer fragment rather than a whole line.
         * Keep bounded storage, but drain an oversized line through its LF. */
        while (!complete) {
            lib_win32_dword read = 0u, i;
            if (!lib_win32_read_console_w(backend->input, text,
                    LIB_CONSOLE_LINE_CAPACITY - 1u, &read, LIB_NULL) || read == 0u) {
                if (lib_win32_wait_for_single_object(backend->stop_event, 0u) !=
                        LIB_WIN32_WAIT_OBJECT_0)
                    lib_win32_interlocked_exchange(&backend->cooked_line_pending, 0);
                console_broker_reader_failed(backend);
                return 0u;
            }
            for (i = 0u; i < read; ++i) {
                if (text[i] == '\n') { complete = LIB_TRUE; break; }
                if (text[i] == '\r') continue;
                if (used == LIB_CONSOLE_LINE_CAPACITY - 1u || text[i] == 0u)
                    overflow = LIB_TRUE;
                else line[used++] = text[i];
            }
        }
        /* Retire only after draining the native line, including its tail. */
        if (lib_win32_wait_for_single_object(backend->stop_event, 0u) == LIB_WIN32_WAIT_OBJECT_0)
            return 0u;
        /* Decode the completed native line once: fragments may divide a
         * surrogate pair. UTF-8 capacity counts bytes, not native units. */
        if (!overflow && used != 0u) {
            lib_i32 bytes = lib_win32_wide_char_to_multi_byte(LIB_WIN32_CP_UTF8,
                LIB_WIN32_WC_ERR_INVALID_CHARS, line, (lib_i32)used,
                event.value.line.text, LIB_CONSOLE_LINE_CAPACITY - 1u,
                LIB_NULL, LIB_NULL);
            if (bytes == 0) overflow = LIB_TRUE;
            else event.value.line.length = (lib_u32)bytes;
        }
        lib_win32_interlocked_exchange(&backend->cooked_line_pending, 0);
        event.kind = overflow ? LIB_CONSOLE_EVENT_REJECTED_LINE : LIB_CONSOLE_EVENT_COOKED_LINE;
        event.binding_generation = backend->generation;
        if (overflow) event.value.line.length = 0u;
        event.value.line.text[event.value.line.length] = '\0';
        if (lib_console_deliver_event(backend->console, &event) != LIB_STATUS_OK)
            console_broker_reader_failed(backend);
    } else {
        lib_win32_handle waits[2] = { backend->stop_event, backend->input };
        while (lib_win32_wait_for_multiple_objects(2u, waits, LIB_WIN32_FALSE, LIB_WIN32_INFINITE) == LIB_WIN32_WAIT_OBJECT_0 + 1u) {
            lib_win32_input_record record;
            lib_win32_dword read = 0u;
            if (!lib_win32_read_console_input_w(backend->input, &record, 1u, &read)) break;
            if (read == 0u) continue;
            if (record.EventType == LIB_WIN32_KEY_EVENT && console_broker_emit_key(backend,
                    &record.Event.KeyEvent) != LIB_STATUS_OK) break;
            if (record.EventType == LIB_WIN32_MOUSE_EVENT && console_broker_emit_mouse(backend,
                    &record.Event.MouseEvent) != LIB_STATUS_OK) break;
            if (record.EventType == LIB_WIN32_FOCUS_EVENT &&
                !record.Event.FocusEvent.bSetFocus &&
                console_broker_emit_input_reset(backend) != LIB_STATUS_OK) break;
        }
        console_broker_reader_failed(backend);
    }
    return 0u;
}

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

static lib_status console_broker_select_output(console_broker_backend *backend,
    lib_win32_handle output)
{
    lib_win32_console_screen_buffer_infoex *previous, *next;
    if (backend->output == output) return LIB_STATUS_OK;
    previous = backend->output == backend->cooked_output ?
        &backend->cooked_display : &backend->raw_display;
    next = output == backend->cooked_output ? &backend->cooked_display : &backend->raw_display;
    /* A failed metadata restore must not replace that buffer's saved state
     * with its half-restored state when the broker rolls back. */
    if (backend->output_ready) {
        previous->cbSize = sizeof(*previous);
        if (!lib_win32_get_console_screen_buffer_info_ex(backend->output, previous))
            return LIB_STATUS_IO_ERROR;
    }
    if (!lib_win32_set_console_active_screen_buffer(output)) return LIB_STATUS_IO_ERROR;
    backend->output = output;
    backend->output_ready = LIB_FALSE;
    if (next->cbSize != 0u) {
        /* Cooked owns native history and cursor. Raw restores metadata here;
         * its retained complete frame establishes capacity, cells and cursor
         * after all potentially destructive native geometry operations. */
        lib_status status = console_broker_apply_display(output, next,
            output == backend->cooked_output);
        if (status != LIB_STATUS_OK)
            return status == LIB_STATUS_UNSUPPORTED ? LIB_STATUS_IO_ERROR : status;
    }
    backend->output_ready = LIB_TRUE;
    return LIB_STATUS_OK;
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

static lib_status console_broker_start_reader(console_broker_backend *backend)
{
    backend->reader_status = LIB_STATUS_OK;
    if (backend->mode == CONSOLE_BROKER_COOKED_LINES)
        lib_win32_interlocked_exchange(&backend->cooked_line_pending, 1);
    backend->reader = lib_win32_create_thread(LIB_NULL, 0u, console_broker_reader,
        backend, 0u, LIB_NULL);
    if (backend->reader == LIB_NULL) {
        lib_win32_interlocked_exchange(&backend->cooked_line_pending, 0);
        return LIB_STATUS_NO_MEMORY;
    }
    return LIB_STATUS_OK;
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

lib_status console_broker_backend_request_cooked_line(
    console_broker_backend *backend)
{
    lib_win32_dword completed;

    if (backend == LIB_NULL ||
        backend->mode != CONSOLE_BROKER_COOKED_LINES ||
        backend->console == LIB_NULL || backend->stop_event == LIB_NULL)
        return LIB_STATUS_INVALID_STATE;
    if (backend->reader != LIB_NULL) {
        if (lib_win32_interlocked_compare_exchange(&backend->cooked_line_pending,
                0, 0) != 0)
            return LIB_STATUS_OK;
        completed = lib_win32_wait_for_single_object(backend->reader, 0u);
        if (completed == LIB_WIN32_WAIT_TIMEOUT) {
            completed = lib_win32_wait_for_single_object(backend->reader, LIB_WIN32_INFINITE);
        }
        if (completed != LIB_WIN32_WAIT_OBJECT_0) return LIB_STATUS_IO_ERROR;
        if (backend->reader_status != LIB_STATUS_OK) return backend->reader_status;
        if (!lib_win32_close_handle(backend->reader)) return LIB_STATUS_IO_ERROR;
        backend->reader = LIB_NULL;
    }
    return console_broker_start_reader(backend);
}

static lib_status console_broker_retire_reader(console_broker_backend *backend)
{
    lib_win32_dword completed;
    lib_status status;

    if (backend == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (backend->reader == LIB_NULL) return LIB_STATUS_OK;
    status = backend->stop_event != LIB_NULL && lib_win32_set_event(backend->stop_event) ?
        LIB_STATUS_OK : LIB_STATUS_IO_ERROR;
    /* The old reader owns input until its exit has been observed. */
    completed = lib_win32_wait_for_single_object(backend->reader, 0u);
    if (status == LIB_STATUS_OK && completed == LIB_WIN32_WAIT_TIMEOUT && backend->mode == CONSOLE_BROKER_COOKED_LINES) {
        lib_win32_input_record wake = { 0 };
        lib_win32_dword written = 0u;
        /* Complete the pending native line. The reader drains it before
           observing stop; the caller flushes any unused wake after join. */
        wake.EventType = LIB_WIN32_KEY_EVENT;
        wake.Event.KeyEvent.bKeyDown = LIB_WIN32_TRUE;
        wake.Event.KeyEvent.wRepeatCount = 1u;
        wake.Event.KeyEvent.wVirtualKeyCode = LIB_WIN32_KEY_RETURN;
        wake.Event.KeyEvent.wVirtualScanCode = (lib_win32_word)lib_win32_map_virtual_key(LIB_WIN32_KEY_RETURN,
            LIB_WIN32_MAPVK_VK_TO_VSC);
        wake.Event.KeyEvent.uChar.AsciiChar = '\r';
        if (!lib_win32_write_console_input_a(backend->input, &wake, 1u, &written) ||
            written != 1u) status = LIB_STATUS_IO_ERROR;
    }
    completed = lib_win32_wait_for_single_object(backend->reader,
        status == LIB_STATUS_OK ? CONSOLE_BROKER_READER_RETIRE_TIMEOUT_MS : 0u);
    if (completed != LIB_WIN32_WAIT_OBJECT_0)
        lib_process_exit_immediate(LIB_STATUS_INTERNAL_ERROR);
    if (status == LIB_STATUS_OK) status = backend->reader_status;
    if (!lib_win32_close_handle(backend->reader) && status == LIB_STATUS_OK)
        status = LIB_STATUS_IO_ERROR;
    backend->reader = LIB_NULL;
    return status;
}

lib_status console_broker_backend_cancel_cooked_line(console_broker_backend *backend,
    lib_bool *out_completed)
{
    lib_status status;
    if (backend == LIB_NULL || out_completed == LIB_NULL ||
        backend->mode != CONSOLE_BROKER_COOKED_LINES || backend->stop_event == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    if (backend->reader == LIB_NULL) {
        *out_completed = LIB_TRUE;
        return LIB_STATUS_OK;
    }
    status = console_broker_retire_reader(backend);
    if (status != LIB_STATUS_OK) return status;
    /* Only inspect completion after join: cancellation may race a successful
     * event delivery. A committed line is not an abandoned editing fragment. */
    *out_completed = backend->cooked_line_pending == 0;
    lib_win32_interlocked_exchange(&backend->cooked_line_pending, 0);
    /* A raced completion is already delivered. Flush only native leftovers,
     * including a synthetic wake that lost that race, never the queued line. */
    if (!lib_win32_flush_console_input_buffer(backend->input))
        return LIB_STATUS_IO_ERROR;
    return lib_win32_reset_event(backend->stop_event) ? LIB_STATUS_OK : LIB_STATUS_IO_ERROR;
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

void console_broker_backend_lock_output(console_broker_backend *backend)
{
    if (backend != LIB_NULL) base_sync_mutex_lock(backend->output_lock);
}

void console_broker_backend_unlock_output(console_broker_backend *backend)
{
    if (backend != LIB_NULL) base_sync_mutex_unlock(backend->output_lock);
}

lib_status console_broker_backend_write_bound(console_broker_backend *backend,
    lib_console *expected_console, lib_u32 expected_generation, const char *text,
    lib_size length)
{
    lib_win32_dword written = 0u;
    lib_i32 count;
    lib_win32_wchar *wide;
    lib_status status;
    if (backend == LIB_NULL || (text == LIB_NULL && length != 0u) ||
        length > (lib_size)LIB_INT32_MAX) return LIB_STATUS_INVALID_ARGUMENT;
    if (length == 0u) return LIB_STATUS_OK;
    count = lib_win32_multi_byte_to_wide_char(LIB_WIN32_CP_UTF8,
        LIB_WIN32_MB_ERR_INVALID_CHARS, text, (lib_i32)length, LIB_NULL, 0);
    if (count == 0) return LIB_STATUS_INVALID_ARGUMENT;
    if ((lib_size)count > LIB_SIZE_MAX / sizeof(*wide)) return LIB_STATUS_LIMIT_EXCEEDED;
    wide = lib_allocate((lib_size)count * sizeof(*wide));
    if (wide == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    if (lib_win32_multi_byte_to_wide_char(LIB_WIN32_CP_UTF8,
            LIB_WIN32_MB_ERR_INVALID_CHARS, text, (lib_i32)length, wide, count) != count) {
        lib_release(wide);
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    console_broker_backend_lock_output(backend);
    status = LIB_STATUS_OK;
    if (backend->console == expected_console &&
        backend->generation == expected_generation) {
        /* A stream write invalidates copied cells, but does not discard the
         * former frame extent that a following frame must clear. */
        backend->previous_columns = backend->previous_rows = 0u;
        status = lib_win32_write_console_w(backend->output, wide, (lib_win32_dword)count,
            &written, LIB_NULL) && written == (lib_win32_dword)count ? LIB_STATUS_OK : LIB_STATUS_IO_ERROR;
    }
    console_broker_backend_unlock_output(backend);
    lib_release(wide);
    return status;
}

static lib_status console_broker_prepare_surface_locked(console_broker_backend *backend,
    const lib_console_text_frame *frame)
{
    if (lib_memory_compare(frame->palette, backend->previous_palette,
            sizeof(frame->palette)) != 0) {
        lib_win32_console_screen_buffer_infoex info;
        lib_u32 index;

        lib_memory_set(&info, 0, sizeof(info));
        info.cbSize = sizeof(info);
        if (lib_win32_get_console_screen_buffer_info_ex(backend->output, &info)) {
            /* Applying metadata may discard cells through a temporary shrink,
             * even when the final backing dimensions are restored. */
            backend->previous_columns = backend->previous_rows = 0u;
            for (index = 0u; index < 16u; ++index)
                info.ColorTable[index] = console_broker_colorref_from_rgb(
                    frame->palette[index]);
            lib_status status = console_broker_apply_display(backend->output, &info,
                LIB_FALSE);
            if (status == LIB_STATUS_OK)
                lib_memory_copy(backend->previous_palette, frame->palette,
                    sizeof(frame->palette));
            else if (status != LIB_STATUS_UNSUPPORTED) return status;
        }
        /* Some terminal hosts cannot apply a palette. Do not mark it applied:
         * another frame may retry while text output remains usable. */
    }
    /* Palette application can also change native buffer/viewport geometry.
     * Establish the write surface after that operation, never before it. */
    if (!console_broker_ensure_text_surface(backend, frame->columns, frame->rows))
        return LIB_STATUS_IO_ERROR;
    return LIB_STATUS_OK;
}

static lib_status console_broker_write_cells_locked(console_broker_backend *backend,
    const lib_console_text_frame *frame)
{
    lib_win32_coord size = { 0, 0 };
    lib_win32_coord position = { 0, 0 };
    lib_win32_small_rect region = { 0, 0, 0, 0 };
    lib_u32 row;

    /* Clear only this frame plus a possible tail written by the prior frame.
     * Host viewport height is not frame content: a 30-row Terminal must not
     * turn every 25-row DOS frame into a 30-row terminal update. */
    if (backend->coverage_rows > frame->rows)
        size.Y = (lib_win32_short)backend->coverage_rows;
    else
        size.Y = (lib_win32_short)frame->rows;
    size.X = (lib_win32_short)(backend->coverage_columns > frame->columns ?
        backend->coverage_columns : frame->columns);
    region.Right = size.X - 1;
    region.Bottom = size.Y - 1;
    lib_size count = (lib_size)size.X * (lib_size)size.Y;
    if (count != backend->cell_count) {
        lib_win32_char_info *cells = lib_allocate(count * sizeof(*cells));
        if (cells == LIB_NULL)
            return LIB_STATUS_NO_MEMORY;
        lib_release(backend->cells);
        backend->cells = cells;
        backend->cell_count = count;
    }
    for (row = 0u; row < (lib_u32)size.Y; ++row) {
        lib_u32 column;
        for (column = 0u; column < (lib_u32)size.X; ++column) {
            lib_size offset = (lib_size)row * (lib_size)size.X + column;
            lib_size source = (lib_size)row * frame->stride + column;
            lib_win32_char_info *cell = &backend->cells[offset];
            if (row < frame->rows && column < frame->columns) {
                cell->Char.UnicodeChar = frame->text[source];
                cell->Attributes = (lib_win32_word)(frame->foreground[source] |
                    (frame->background[source] << 4u) |
                    (frame->underline[source] ? LIB_WIN32_COMMON_LVB_UNDERSCORE : 0u));
            } else {
                cell->Char.UnicodeChar = ' ';
                cell->Attributes = 0;
            }
        }
    }
    /* A failed or clipped write may already have changed some cells. The
     * completed-frame cache is invalid, but its former coverage remains
     * part of the next retry's rectangle. */
    backend->previous_columns = backend->previous_rows = 0u;
    backend->coverage_rows = (lib_u16)size.Y;
    backend->coverage_columns = (lib_u16)size.X;
    if (!lib_win32_write_console_output_w(backend->output, backend->cells, size, position,
            &region) || region.Left != 0 || region.Top != 0 ||
            region.Right != size.X - 1 ||
            region.Bottom != size.Y - 1) {
        return LIB_STATUS_IO_ERROR;
    }
    return LIB_STATUS_OK;
}

static lib_status console_broker_write_cursor_locked(console_broker_backend *backend,
    const lib_console_text_frame *frame)
{
    lib_win32_coord position = { 0, 0 };
    lib_win32_console_cursor_info cursor;
    cursor.dwSize = frame->cursor_bottom >= frame->cursor_top &&
        frame->font_height != 0u ? (lib_win32_dword)((frame->cursor_bottom -
            frame->cursor_top + 1u) * 100u / frame->font_height) : 100u;
    if (cursor.dwSize == 0u || cursor.dwSize > 100u) cursor.dwSize = 100u;
    cursor.bVisible = frame->cursor_visible != 0u && frame->cursor_phase != 0u &&
        frame->cursor_column >= 0 && frame->cursor_row >= 0 &&
        frame->cursor_column < (lib_i32)frame->columns &&
        frame->cursor_row < (lib_i32)frame->rows;
    if (cursor.bVisible) {
        position.X = (lib_win32_short)frame->cursor_column;
        position.Y = (lib_win32_short)frame->cursor_row;
        if (!lib_win32_set_console_cursor_position(backend->output, position))
            return LIB_STATUS_IO_ERROR;
    }
    if (!lib_win32_set_console_cursor_info(backend->output, &cursor))
        return LIB_STATUS_IO_ERROR;
    return LIB_STATUS_OK;
}

static lib_status console_broker_write_text_frame_locked(console_broker_backend *backend,
    const lib_console_text_frame *frame)
{
    lib_status status = console_broker_prepare_surface_locked(backend, frame);
    if (status != LIB_STATUS_OK) return status;
    if (!frame->cells_unchanged || backend->previous_columns != frame->columns ||
        backend->previous_rows != frame->rows) {
        status = console_broker_write_cells_locked(backend, frame);
        if (status != LIB_STATUS_OK) return status;
    }
    status = console_broker_write_cursor_locked(backend, frame);
    if (status != LIB_STATUS_OK) return status;
    /* Reuse refers to a fully successful output, including its cursor. */
    backend->previous_columns = frame->columns;
    backend->previous_rows = frame->rows;
    backend->coverage_rows = frame->rows;
    backend->coverage_columns = frame->columns;
    return LIB_STATUS_OK;
}

lib_status console_broker_backend_write_text_frame_bound(console_broker_backend *backend,
    lib_console *expected_console, lib_u32 expected_generation,
    const lib_console_text_frame *frame)
{
    lib_status status = LIB_STATUS_OK;

    if (backend == LIB_NULL || frame == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    /* COORD/SMALL_RECT use signed 16-bit coordinates. This is a backend
     * capability boundary, not a public text-frame storage limit. */
    if (frame->columns > LIB_INT16_MAX || frame->rows > LIB_INT16_MAX)
        return LIB_STATUS_UNSUPPORTED;
    console_broker_backend_lock_output(backend);
    if (backend->console == expected_console && backend->generation == expected_generation)
        status = console_broker_write_text_frame_locked(backend, frame);
    console_broker_backend_unlock_output(backend);
    return status;
}

void console_broker_backend_lock_transaction(console_broker_backend *backend)
{ base_sync_mutex_lock(backend->transaction_lock); }
void console_broker_backend_unlock_transaction(console_broker_backend *backend)
{ base_sync_mutex_unlock(backend->transaction_lock); }
