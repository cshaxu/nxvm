#include "lib/types/atomic_interface.h"
#include "lib/types/test_interface.h"
#include "lib/types/os_scalar_interface.h"
#include "lib/types/os_input_interface.h"
#include "lib/types/os_window_interface.h"
#include "lib/types/os_console_interface.h"
#include "lib/types/os_sync_interface.h"
#include "lib/console/binding_interface.h"

static lib_i32 lib_console_win32_test_line_size = -1;
static lib_bool lib_console_win32_test_cancel_after_wait;
static lib_win32_bool LIB_WIN32_WINAPI lib_console_win32_test_read_line(lib_win32_handle input, lib_win32_lpvoid bytes, lib_win32_dword length,
    lib_win32_lpdword read, lib_win32_lpvoid reserved)
{
    (void)input; (void)length; (void)reserved;
    if (lib_console_win32_test_line_size < 0) return LIB_WIN32_FALSE;
    *(lib_win32_wchar *)bytes = '\n';
    *read = (lib_win32_dword)lib_console_win32_test_line_size;
    return LIB_WIN32_TRUE;
}
static lib_win32_dword LIB_WIN32_WINAPI lib_console_win32_test_wait(lib_win32_handle handle, lib_win32_dword timeout)
{
    lib_win32_dword result = lib_win32_wait_for_single_object(handle, timeout);
    if (lib_console_win32_test_cancel_after_wait) {
        lib_console_win32_test_cancel_after_wait = LIB_FALSE;
        lib_test_assert(result == LIB_WIN32_WAIT_TIMEOUT && lib_win32_set_event(handle));
    }
    return result;
}
static lib_win32_input_record lib_console_win32_test_records[9];
static lib_u32 lib_console_win32_test_record_count, lib_console_win32_test_record_index, lib_console_win32_test_raw_count;
static lib_key_record lib_console_win32_test_raw_keys[16];
static lib_console_raw_mouse lib_console_win32_test_raw_mouse;
static lib_win32_bool LIB_WIN32_WINAPI lib_console_win32_test_read_wide(lib_win32_handle input, lib_win32_input_record *record, lib_win32_dword length, lib_win32_lpdword read)
{
    (void)input; lib_test_assert(length == 1 && lib_console_win32_test_record_index < lib_console_win32_test_record_count);
    *record = lib_console_win32_test_records[lib_console_win32_test_record_index++]; *read = 1; return LIB_WIN32_TRUE;
}
static lib_win32_dword LIB_WIN32_WINAPI lib_console_win32_test_failed_wait(lib_win32_dword count, const lib_win32_handle *handles, lib_win32_bool all, lib_win32_dword timeout)
{ (void)count; (void)handles; (void)all; (void)timeout;
  return lib_console_win32_test_record_index < lib_console_win32_test_record_count ? LIB_WIN32_WAIT_OBJECT_0 + 1 : LIB_WIN32_WAIT_FAILED; }
#undef lib_win32_read_console_input_w
#define lib_win32_read_console_input_w lib_console_win32_test_read_wide
#undef lib_win32_read_console_w
#undef lib_win32_wait_for_multiple_objects
#undef lib_win32_wait_for_single_object
#define lib_win32_wait_for_single_object lib_console_win32_test_wait
#define lib_win32_read_console_w lib_console_win32_test_read_line
#define lib_win32_wait_for_multiple_objects lib_console_win32_test_failed_wait
#include "lib/console/win32/reader.c"

static lib_i32 lib_console_win32_test_failures, lib_console_win32_test_redraws, lib_console_win32_test_resets;
static void lib_console_win32_test_receive(void *context, const lib_console_event *event)
{
    (void)context;
    if (event->kind == LIB_CONSOLE_EVENT_INPUT_RESET) {
        lib_test_assert(lib_console_win32_test_record_index == 9);
        ++lib_console_win32_test_resets;
        return;
    }
    if (event->kind == LIB_CONSOLE_EVENT_REDRAW) {
        ++lib_console_win32_test_redraws;
        return;
    }
    if (event->kind == LIB_CONSOLE_EVENT_RAW_MOUSE) {
        lib_console_win32_test_raw_mouse = event->value.raw_mouse;
        return;
    }
    if (event->kind == LIB_CONSOLE_EVENT_RAW_KEY) {
        lib_test_assert(lib_console_win32_test_raw_count < 16);
        lib_console_win32_test_raw_keys[lib_console_win32_test_raw_count++] = event->value.raw_key;
        return;
    }
    lib_test_assert(event->kind == LIB_CONSOLE_EVENT_IO_FAILURE);
    ++lib_console_win32_test_failures;
}

static void lib_console_win32_test_check_raw_input(lib_console_backend *backend)
{
    lib_console_win32_test_record_index = 0;
    lib_atomic_i32_store_explicit(&backend->redraw_pending, 0, LIB_MEMORY_ORDER_RELAXED);
    backend->generation = 1u;
    backend->mode = LIB_CONSOLE_RAW_EVENTS;
    lib_console_win32_test_record_count = 5;
    for (lib_u32 i = 0; i < lib_console_win32_test_record_count; ++i) {
        lib_console_win32_test_records[i].EventType = LIB_WIN32_KEY_EVENT;
        lib_console_win32_test_records[i].Event.KeyEvent.bKeyDown = LIB_WIN32_TRUE;
        lib_console_win32_test_records[i].Event.KeyEvent.wRepeatCount = i == 0 ? 5 : 1;
        lib_console_win32_test_records[i].Event.KeyEvent.uChar.UnicodeChar =
            i == 0 ? 0x4e00 : i == 1 ? 0xd83d : i == 2 ? 0xde00 : 0;
    }
    lib_console_win32_test_records[3].Event.KeyEvent.bKeyDown = LIB_WIN32_FALSE;
    lib_console_win32_test_records[3].Event.KeyEvent.wRepeatCount = 5; /* one physical release */
    lib_console_win32_test_records[3].Event.KeyEvent.wVirtualKeyCode = 'A';
    lib_console_win32_test_records[3].Event.KeyEvent.wVirtualScanCode = 0x1e;
    lib_console_win32_test_records[4].Event.KeyEvent.wRepeatCount = 0; /* preserve synthetic single record */
    lib_console_win32_test_records[4].Event.KeyEvent.wVirtualKeyCode = LIB_WIN32_KEY_CONTROL;
    lib_console_win32_test_records[4].Event.KeyEvent.wVirtualScanCode = 0x1d;
    lib_console_win32_test_records[4].Event.KeyEvent.dwControlKeyState = LIB_WIN32_ENHANCED_KEY | LIB_WIN32_RIGHT_CTRL_PRESSED;
    lib_console_win32_test_records[5].EventType = lib_console_win32_test_records[6].EventType = LIB_WIN32_WINDOW_BUFFER_SIZE_EVENT;
    lib_console_win32_test_records[7].EventType = lib_console_win32_test_records[8].EventType = LIB_WIN32_FOCUS_EVENT;
    lib_console_win32_test_records[7].Event.FocusEvent.bSetFocus = LIB_WIN32_TRUE;
    lib_console_win32_test_records[8].Event.FocusEvent.bSetFocus = LIB_WIN32_FALSE;
    lib_console_win32_test_record_count = 9;
    lib_console_win32_reader(backend);
    lib_test_assert(lib_console_win32_test_record_index == 9 && lib_console_win32_test_resets == 1 && lib_console_win32_test_raw_count == 5 && lib_console_win32_test_failures == 3 && lib_console_win32_test_redraws == 1);
    for (lib_u32 i = 0; i < lib_console_win32_test_raw_count; ++i) {
        const lib_win32_key_event_record *key = &lib_console_win32_test_records[i].Event.KeyEvent;
        lib_test_assert(lib_console_win32_test_raw_keys[i].utf16 == key->uChar.UnicodeChar &&
            lib_console_win32_test_raw_keys[i].repeat_count == key->wRepeatCount &&
            lib_console_win32_test_raw_keys[i].pressed == (key->bKeyDown != 0) &&
            lib_console_win32_test_raw_keys[i].virtual_key == key->wVirtualKeyCode &&
            lib_console_win32_test_raw_keys[i].scan_code == key->wVirtualScanCode &&
            lib_console_win32_test_raw_keys[i].control_state == key->dwControlKeyState);
    }
    lib_win32_key_event_record key = {0};
    key.bKeyDown = LIB_WIN32_TRUE;
    key.wRepeatCount = 1;
    key.wVirtualKeyCode = ' ';
    key.wVirtualScanCode = 0x39;
    key.uChar.UnicodeChar = 0x20;
    lib_test_assert(lib_console_win32_emit_key(backend, &key) == LIB_STATUS_OK);
    key.uChar.UnicodeChar = 0x3000;
    lib_test_assert(lib_console_win32_emit_key(backend, &key) == LIB_STATUS_OK);
    lib_test_assert(lib_console_win32_test_raw_count == 7 && lib_console_win32_test_raw_keys[5].utf16 == 0x20 && lib_console_win32_test_raw_keys[6].utf16 == 0x3000);
}

static void lib_console_win32_test_check_mouse(lib_console_backend *backend)
{
    lib_win32_mouse_event_record mouse = {0};
    mouse.dwMousePosition.X = 7; mouse.dwMousePosition.Y = 9;
    mouse.dwButtonState = LIB_WIN32_FROM_LEFT_1ST_BUTTON_PRESSED | LIB_WIN32_RIGHTMOST_BUTTON_PRESSED;
    lib_test_assert(lib_console_win32_emit_mouse(backend, &mouse) == LIB_STATUS_OK);
    lib_test_assert(lib_console_win32_test_raw_mouse.column == 7 && lib_console_win32_test_raw_mouse.row == 9 &&
        lib_console_win32_test_raw_mouse.buttons == (LIB_MOUSE_BUTTON_LEFT | LIB_MOUSE_BUTTON_RIGHT));
    const lib_win32_dword native_buttons[] = { 0u,
        LIB_WIN32_FROM_LEFT_1ST_BUTTON_PRESSED, LIB_WIN32_RIGHTMOST_BUTTON_PRESSED,
        LIB_WIN32_FROM_LEFT_2ND_BUTTON_PRESSED, LIB_WIN32_FROM_LEFT_3RD_BUTTON_PRESSED,
        LIB_WIN32_FROM_LEFT_4TH_BUTTON_PRESSED };
    const lib_u32 neutral_buttons[] = { 0u, LIB_MOUSE_BUTTON_LEFT, LIB_MOUSE_BUTTON_RIGHT,
        LIB_MOUSE_BUTTON_MIDDLE, LIB_MOUSE_BUTTON_X1, LIB_MOUSE_BUTTON_X2 };
    for (lib_size i = 0; i < sizeof(native_buttons) / sizeof(native_buttons[0]); ++i) {
        mouse.dwButtonState = native_buttons[i];
        mouse.dwEventFlags = 0u;
        lib_test_assert(lib_console_win32_emit_mouse(backend, &mouse) == LIB_STATUS_OK);
        lib_test_assert(lib_console_win32_test_raw_mouse.buttons == neutral_buttons[i] && !lib_console_win32_test_raw_mouse.double_click);
        if (i == 0u) continue;
        mouse.dwEventFlags = LIB_WIN32_DOUBLE_CLICK;
        lib_test_assert(lib_console_win32_emit_mouse(backend, &mouse) == LIB_STATUS_OK);
        lib_test_assert(lib_console_win32_test_raw_mouse.buttons == neutral_buttons[i] && lib_console_win32_test_raw_mouse.double_click);
    }
    mouse.dwEventFlags = LIB_WIN32_MOUSE_WHEELED;
    mouse.dwButtonState = (30u << 16) | LIB_WIN32_FROM_LEFT_1ST_BUTTON_PRESSED | LIB_WIN32_FROM_LEFT_3RD_BUTTON_PRESSED;
    lib_test_assert(lib_console_win32_emit_mouse(backend, &mouse) == LIB_STATUS_OK);
    lib_test_assert(!lib_console_win32_test_raw_mouse.double_click && lib_console_win32_test_raw_mouse.wheel_y == 30 && lib_console_win32_test_raw_mouse.wheel_x == 0 &&
        lib_console_win32_test_raw_mouse.buttons == (LIB_MOUSE_BUTTON_LEFT | LIB_MOUSE_BUTTON_X1));
    mouse.dwEventFlags = LIB_WIN32_MOUSE_HWHEELED;
    mouse.dwButtonState = (lib_u32)-120 << 16;
    lib_test_assert(lib_console_win32_emit_mouse(backend, &mouse) == LIB_STATUS_OK);
    lib_test_assert(lib_console_win32_test_raw_mouse.wheel_x == -120 && lib_console_win32_test_raw_mouse.wheel_y == 0 && !lib_console_win32_test_raw_mouse.buttons);
}

int main(void)
{
    lib_console_backend backend = { 0 };
    lib_test_assert(lib_console_create(&backend.console) == LIB_STATUS_OK);
    lib_console_set_event_sink(backend.console, lib_console_win32_test_receive, LIB_NULL);
    lib_console_set_generation(backend.console, 1u);
    backend.generation = 1u;
    backend.stop_event = lib_win32_create_event_a(LIB_NULL, LIB_WIN32_TRUE, LIB_WIN32_FALSE, LIB_NULL);
    lib_test_assert(backend.stop_event);
    for (lib_i32 mode = 0; mode != 2; ++mode) {
        backend.mode = mode == 0 ? LIB_CONSOLE_RAW_EVENTS : LIB_CONSOLE_COOKED_LINES;
        lib_win32_reset_event(backend.stop_event);
        lib_console_win32_reader(&backend);
        lib_test_assert(lib_console_win32_test_failures == mode + 1);
        lib_win32_set_event(backend.stop_event);
        lib_console_win32_reader(&backend);
        lib_test_assert(lib_console_win32_test_failures == mode + 1);
    }
    lib_win32_reset_event(backend.stop_event);
    backend.generation = 2u;
    lib_console_win32_reader(&backend);
    lib_test_assert(lib_console_win32_test_failures == 2);
    backend.mode = LIB_CONSOLE_RAW_EVENTS;
    lib_console_win32_test_records[0].EventType = lib_console_win32_test_records[1].EventType = LIB_WIN32_WINDOW_BUFFER_SIZE_EVENT;
    lib_console_win32_test_record_count = 2;
    lib_console_win32_reader(&backend);
    lib_test_assert(lib_console_win32_test_failures == 2 && !lib_console_win32_test_redraws);
    lib_console_win32_test_check_raw_input(&backend);
    lib_console_win32_test_check_mouse(&backend);
    /* Cancel immediately after the stop check. Neither a failed read, EOF
     * nor a complete line rejected by a missing sink was delivered. */
    backend.mode = LIB_CONSOLE_COOKED_LINES;
    for (lib_i32 size = -1; size <= 1; ++size) {
        lib_i32 failures = lib_console_win32_test_failures;
        lib_console_win32_test_cancel_after_wait = LIB_TRUE;
        lib_console_win32_test_line_size = size;
        if (size == 1) lib_console_set_event_sink(backend.console, LIB_NULL, LIB_NULL);
        lib_win32_reset_event(backend.stop_event);
        backend.cooked_line_pending = 1;
        backend.reader_status = LIB_STATUS_OK;
        lib_console_win32_reader(&backend);
        lib_test_assert(!lib_console_win32_test_cancel_after_wait);
        lib_test_assert(!backend.cooked_line_pending && backend.reader_status == LIB_STATUS_IO_ERROR);
        lib_test_assert(lib_console_win32_test_failures == failures + (size != 1));
    }
    lib_win32_close_handle(backend.stop_event);
    lib_console_release(backend.console);
    return 0;
}
