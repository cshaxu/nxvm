#include "lib/types/memory_interface.h"
#include "lib/types/process_interface.h"
#include "lib/console-broker/win32/backend.h"
#include "lib/types/win32/text_interface.h"

/* This is a liveness boundary, not an input debounce or product timer.
 * Normal cancellation completes immediately.  If the native Console does not
 * retire its sole reader in this interval, host I/O is no longer trustworthy
 * and the broker fails closed instead of hanging the control thread. */
#define CONSOLE_BROKER_READER_RETIRE_TIMEOUT_MS 2000u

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

static void console_broker_deliver_line(console_broker_backend *backend,
    const lib_win32_wchar *line, lib_u32 used, lib_bool overflow)
{
    lib_console_event event = { 0 };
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
    event.value.line.text[event.value.line.length] = '\0';
    if (lib_console_deliver_event(backend->console, &event) != LIB_STATUS_OK)
        console_broker_reader_failed(backend);
}

static void console_broker_read_line(console_broker_backend *backend)
{
    lib_win32_wchar text[LIB_CONSOLE_LINE_CAPACITY];
    lib_win32_wchar line[LIB_CONSOLE_LINE_CAPACITY];
    lib_u32 used = 0u;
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
            return;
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
        return;
    console_broker_deliver_line(backend, line, used, overflow);
}

static void console_broker_read_raw(console_broker_backend *backend)
{
    lib_win32_handle waits[2] = { backend->stop_event, backend->input };
    while (lib_win32_wait_for_multiple_objects(2u, waits, LIB_WIN32_FALSE,
            LIB_WIN32_INFINITE) == LIB_WIN32_WAIT_OBJECT_0 + 1u) {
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

static lib_win32_dword LIB_WIN32_WINAPI console_broker_reader(void *context)
{
    console_broker_backend *backend = (console_broker_backend *)context;
    if (backend->mode == CONSOLE_BROKER_COOKED_LINES)
        console_broker_read_line(backend);
    else
        console_broker_read_raw(backend);
    return 0u;
}

lib_status console_broker_start_reader(console_broker_backend *backend)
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

lib_status console_broker_retire_reader(console_broker_backend *backend)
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
