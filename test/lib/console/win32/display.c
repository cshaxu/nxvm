#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"
#include "lib/types/os_scalar_interface.h"
#include "lib/types/os_file_interface.h"
#include "lib/types/os_window_interface.h"
#include "lib/types/os_process_interface.h"
#include "lib/types/file_interface.h"
#include "lib/types/os_console_interface.h"
#include "lib/types/os_sync_interface.h"
#include "lib/base/sync_interface.h"
#include "../display_interface.h"

static lib_win32_handle frame_drawn;

test_display_probe display_probe;
static lib_win32_bool LIB_WIN32_WINAPI set_frame_cursor(lib_win32_handle output,
    const lib_win32_console_cursor_info *cursor)
{
    lib_win32_bool result = lib_win32_set_console_cursor_info(output, cursor);
    if (result && frame_drawn != LIB_NULL) lib_win32_set_event(frame_drawn);
    return result;
}
#undef lib_win32_set_console_cursor_info
#define lib_win32_set_console_cursor_info set_frame_cursor

lib_status test_display_create_mutex(base_sync_mutex **out)
{
    if (++display_probe.mutex_creates == display_probe.fail_mutex) { *out = LIB_NULL; return LIB_STATUS_NO_MEMORY; }
    lib_status status = base_sync_mutex_create(out);
    if (status == LIB_STATUS_OK) ++display_probe.live_mutexes;
    return status;
}
void test_display_destroy_mutex(base_sync_mutex *mutex)
{
    if (mutex != LIB_NULL) { lib_test_assert(display_probe.live_mutexes); --display_probe.live_mutexes; }
    base_sync_mutex_destroy(mutex);
}

/* Native display I/O, deterministic reader/startup failures. The test owns a
 * hidden Console; it never changes the developer's Console or its input. */
static lib_win32_bool LIB_WIN32_WINAPI resize_buffer(lib_win32_handle output, lib_win32_coord size)
{
    if (display_probe.fail_resize) { display_probe.fail_resize = 0; return LIB_WIN32_FALSE; }
    if (display_probe.ignore_resize) { display_probe.ignore_resize = 0; return LIB_WIN32_TRUE; }
    return lib_win32_set_console_screen_buffer_size(output, size);
}
static lib_win32_bool LIB_WIN32_WINAPI query_display(lib_win32_handle output, lib_win32_console_screen_buffer_infoex *info)
{
    if (display_probe.fail_query) { display_probe.fail_query = 0; return LIB_WIN32_FALSE; }
    return lib_win32_get_console_screen_buffer_info_ex(output, info);
}
static lib_win32_bool LIB_WIN32_WINAPI restore_display(lib_win32_handle output, lib_win32_console_screen_buffer_infoex *info)
{
    if (display_probe.fail_restore) { display_probe.fail_restore = 0; return LIB_WIN32_FALSE; }
    return lib_win32_set_console_screen_buffer_info_ex(output, info);
}
static lib_win32_handle LIB_WIN32_WINAPI allocate_screen(lib_win32_dword access, lib_win32_dword share,
    const lib_win32_security_attributes *security, lib_win32_dword flags, lib_win32_lpvoid reserved)
{
    if (display_probe.fail_allocate) { display_probe.fail_allocate = 0; return LIB_WIN32_INVALID_HANDLE_VALUE; }
    return lib_win32_create_console_screen_buffer(access, share, security, flags, reserved);
}
static lib_win32_bool LIB_WIN32_WINAPI select_screen(lib_win32_handle output)
{
    if (display_probe.fail_select) { display_probe.fail_select = 0; return LIB_WIN32_FALSE; }
    return lib_win32_set_console_active_screen_buffer(output);
}
static lib_win32_handle LIB_WIN32_WINAPI start_reader(lib_win32_lpsecurity_attributes attributes, lib_win32_size_t size,
    lib_win32_thread_start_routine entry, lib_win32_lpvoid arg, lib_win32_dword flags, lib_win32_lpdword id)
{
    (void)attributes; (void)size; (void)entry; (void)arg; (void)flags; (void)id;
    if (display_probe.fail_reader) { display_probe.fail_reader = 0; return LIB_NULL; }
    return lib_win32_create_event_a(LIB_NULL, LIB_WIN32_TRUE, LIB_WIN32_TRUE, LIB_NULL);
}
/* Record the exact host sequence without activating a desktop window. */
static void hide_owned_console(void)
{ lib_win32_show_window(lib_win32_get_console_window(), LIB_WIN32_SW_HIDE); }
static lib_win32_hwnd focus_window;
static lib_win32_bool minimized, accepted;
static const char *focus_steps = "";

static void focus_step(lib_win32_hwnd window, char step)
{
    lib_test_assert(window == focus_window && *focus_steps == step);
    ++focus_steps;
}
#undef lib_win32_create_console_screen_buffer
#define lib_win32_create_console_screen_buffer allocate_screen
#undef lib_win32_set_console_active_screen_buffer
#define lib_win32_set_console_active_screen_buffer select_screen
#undef lib_win32_create_thread
#define lib_win32_create_thread start_reader
#undef lib_win32_get_console_window
#define lib_win32_get_console_window() (focus_step(focus_window, 'W'), focus_window)
#undef lib_win32_is_iconic
#define lib_win32_is_iconic(w) (focus_step(w, 'I'), minimized)
#undef lib_win32_show_window
#define lib_win32_show_window(w, cmd) (focus_step(w, (cmd) == LIB_WIN32_SW_RESTORE ? 'R' : '?'), accepted)
#undef lib_win32_set_foreground_window
#define lib_win32_set_foreground_window(w) (focus_step(w, 'F'), accepted)
#undef lib_win32_set_active_window
#define lib_win32_set_active_window(w) (focus_step(w, 'A'), accepted ? (w) : LIB_NULL)
#undef lib_win32_set_focus
#define lib_win32_set_focus(w) (focus_step(w, 'K'), accepted ? (w) : LIB_NULL)
#undef lib_win32_get_console_screen_buffer_info_ex
#define lib_win32_get_console_screen_buffer_info_ex query_display
#undef lib_win32_set_console_screen_buffer_info_ex
#define lib_win32_set_console_screen_buffer_info_ex restore_display
#undef lib_win32_set_console_screen_buffer_size
#define lib_win32_set_console_screen_buffer_size resize_buffer
#define base_sync_mutex_create test_display_create_mutex
#define base_sync_mutex_destroy test_display_destroy_mutex
#include "lib/console/win32/reader.c"
#include "lib/console/win32/output.c"
#include "lib/console/win32/console.c"

static void expect_focus(const char *steps)
{
    focus_steps = steps;
    lib_console_request_focus();
    lib_test_assert(!*focus_steps);
}

static void test_display_focus(void)
{
    expect_focus("W");
    focus_window = (lib_win32_hwnd)&focus_window;
    accepted = LIB_WIN32_TRUE;
    expect_focus("WIFAK");
    minimized = LIB_WIN32_TRUE;
    expect_focus("WIRFAK");
    minimized = accepted = LIB_WIN32_FALSE;
    expect_focus("WIFAK");
}

/* A Console buffer can be wider or taller than the native window which its
 * current font and display can show. Keep the requested viewport shape where
 * possible, but make every test setup legal for the host that runs it. */
static void set_supported_viewport(lib_win32_handle output, lib_win32_small_rect *viewport)
{
    lib_win32_console_screen_buffer_info info;
    lib_i32 width = viewport->Right - viewport->Left + 1;
    lib_i32 height = viewport->Bottom - viewport->Top + 1;
    lib_i32 maximum_width;
    lib_i32 maximum_height;

    lib_test_assert(lib_win32_get_console_screen_buffer_info(output, &info));
    maximum_width = info.dwMaximumWindowSize.X;
    maximum_height = info.dwMaximumWindowSize.Y;
    lib_test_assert(maximum_width > 0 && maximum_height > 0);
    if (width > maximum_width) width = maximum_width;
    if (height > maximum_height) height = maximum_height;
    if (viewport->Left + width > info.dwSize.X) viewport->Left = info.dwSize.X - width;
    if (viewport->Top + height > info.dwSize.Y) viewport->Top = info.dwSize.Y - height;
    viewport->Right = (lib_win32_short)(viewport->Left + width - 1);
    viewport->Bottom = (lib_win32_short)(viewport->Top + height - 1);
    lib_test_assert(lib_win32_set_console_window_info(output, LIB_WIN32_TRUE, viewport));
}

static lib_win32_handle open_console_output(void)
{
    lib_win32_handle output = lib_win32_create_file_a("CONOUT$",
        LIB_WIN32_GENERIC_READ | LIB_WIN32_GENERIC_WRITE,
        LIB_WIN32_FILE_SHARE_READ | LIB_WIN32_FILE_SHARE_WRITE, LIB_NULL,
        LIB_WIN32_OPEN_EXISTING, 0, LIB_NULL);
    lib_test_assert(output != LIB_WIN32_INVALID_HANDLE_VALUE);
    return output;
}

static void prepare_output_surface(lib_win32_coord size,
    lib_win32_small_rect *viewport)
{
    lib_win32_handle output = open_console_output();
    lib_win32_small_rect initial = { 0, 0, 19, 9 };

    set_supported_viewport(output, &initial);
    lib_test_assert(lib_win32_set_console_screen_buffer_size(output, size));
    set_supported_viewport(output, viewport);
    lib_test_assert(lib_win32_close_handle(output));
}

typedef struct display_snapshot {
    lib_win32_console_screen_buffer_infoex info;
    lib_win32_console_cursor_info cursor;
    lib_win32_dword mode;
    lib_i16 columns;
    lib_i16 rows;
    lib_win32_char_info cells[120 * 30];
} display_snapshot;

static void snapshot(display_snapshot *s)
{
    lib_win32_handle output = open_console_output();
    lib_win32_coord size, origin = {0, 0};
    lib_win32_small_rect region;
    lib_memory_set(s, 0, sizeof(*s));
    s->info.cbSize = sizeof(s->info);
    lib_test_assert(lib_win32_get_console_screen_buffer_info_ex(output, &s->info));
    lib_test_assert(lib_win32_get_console_cursor_info(output, &s->cursor));
    lib_test_assert(lib_win32_get_console_mode(output, &s->mode));
    s->columns = s->info.srWindow.Right - s->info.srWindow.Left + 1;
    s->rows = s->info.srWindow.Bottom - s->info.srWindow.Top + 1;
    if (s->columns > 120) s->columns = 120;
    if (s->rows > 30) s->rows = 30;
    lib_test_assert(s->columns > 0 && s->rows > 0);
    size = (lib_win32_coord){s->columns, s->rows};
    region = s->info.srWindow;
    region.Right = (lib_win32_short)(region.Left + s->columns - 1);
    region.Bottom = (lib_win32_short)(region.Top + s->rows - 1);
    lib_test_assert(lib_win32_read_console_output_w(output, s->cells, size, origin, &region));
    lib_test_assert(lib_win32_close_handle(output));
}

static void expect_display(const display_snapshot *expected)
{
    display_snapshot actual;
    display_snapshot normalized;
    lib_size cells;
    static lib_u32 checkpoint;

    snapshot(&actual);
    normalized = *expected;
    /* A Console host may reduce its visible maximum while keeping the saved
     * backing buffer and display metadata intact.  Restore must preserve every
     * visible cell that the current native geometry can expose; it cannot make
     * an unavailable physical row visible. */
    normalized.info.dwMaximumWindowSize = actual.info.dwMaximumWindowSize;
    lib_test_assert(lib_console_fit_viewport(&normalized.info.srWindow,
        &expected->info.srWindow, normalized.info.dwSize,
        normalized.info.dwMaximumWindowSize));
    normalized.columns = normalized.info.srWindow.Right - normalized.info.srWindow.Left + 1;
    normalized.rows = normalized.info.srWindow.Bottom - normalized.info.srWindow.Top + 1;
    cells = (lib_size)normalized.columns * (lib_size)normalized.rows;
    ++checkpoint;
    if (lib_memory_compare(&actual.info, &normalized.info, sizeof(actual.info)) != 0 ||
        lib_memory_compare(&actual.cursor, &normalized.cursor, sizeof(actual.cursor)) != 0 ||
        actual.mode != normalized.mode || actual.columns != normalized.columns ||
        actual.rows != normalized.rows ||
        lib_memory_compare(actual.cells, normalized.cells,
            cells * sizeof(actual.cells[0])) != 0) {
        lib_c_fprintf(lib_c_stderr, "display checkpoint %u: size %d,%d/%d,%d cursor %d,%d/%d,%d viewport %d,%d,%d,%d/%d,%d,%d,%d cells=%d palette=%d cursor-style=%d mode=%lu/%lu\n",
            checkpoint, actual.info.dwSize.X, actual.info.dwSize.Y,
            normalized.info.dwSize.X, normalized.info.dwSize.Y,
            actual.info.dwCursorPosition.X, actual.info.dwCursorPosition.Y,
            normalized.info.dwCursorPosition.X, normalized.info.dwCursorPosition.Y,
            actual.info.srWindow.Left, actual.info.srWindow.Top, actual.info.srWindow.Right, actual.info.srWindow.Bottom,
            normalized.info.srWindow.Left, normalized.info.srWindow.Top, normalized.info.srWindow.Right, normalized.info.srWindow.Bottom,
            lib_memory_compare(actual.cells, normalized.cells, cells * sizeof(actual.cells[0])),
            lib_memory_compare(actual.info.ColorTable, normalized.info.ColorTable, sizeof(actual.info.ColorTable)),
            lib_memory_compare(&actual.cursor, &normalized.cursor, sizeof(actual.cursor)), actual.mode, normalized.mode);
    }
    lib_test_assert(lib_memory_compare(&actual.info, &normalized.info, sizeof(actual.info)) == 0);
    lib_test_assert(lib_memory_compare(&actual.cursor, &normalized.cursor, sizeof(actual.cursor)) == 0);
    lib_test_assert(actual.mode == normalized.mode);
    lib_test_assert(actual.columns == normalized.columns && actual.rows == normalized.rows);
    lib_test_assert(lib_memory_compare(actual.cells, normalized.cells,
        cells * sizeof(actual.cells[0])) == 0);
}

static void expect_raw_frame(lib_win32_handle output, const lib_console_text_frame *frame)
{
    lib_win32_coord origin = {0, 0}, size = {80, 25};
    lib_win32_small_rect region = {0, 0, 79, 24};
    lib_win32_char_info cells[80 * 25];
    lib_test_assert(lib_win32_read_console_output_w(output, cells, size, origin, &region));
    lib_test_assert(region.Left == 0 && region.Top == 0 && region.Right == 79 && region.Bottom == 24);
    for (lib_u32 i = 0; i < 80 * 25; ++i) {
        lib_test_assert(cells[i].Char.UnicodeChar == frame->cells[i].character);
        lib_test_assert(cells[i].Attributes == (0x1eu |
            (frame->cells[i].underline ? LIB_WIN32_COMMON_LVB_UNDERSCORE : 0u)));
    }
}

static display_snapshot saved[3];
static lib_win32_console_screen_buffer_info extent_before;
static lib_win32_small_rect viewport;

void test_display_prepare(lib_i16 columns, lib_i16 rows, lib_i32 scrolled)
{
    lib_win32_coord extent = {columns, rows};
    viewport = (lib_win32_small_rect){0, 0, 19, 9};
    viewport.Right = scrolled == 2 ? 19 : columns - 1;
    viewport.Bottom = scrolled == 2 ? 9 : rows < 30 ? rows - 1 : 29;
    if (scrolled == 1) {
        viewport.Top = 2; viewport.Bottom += 2;
    }
    prepare_output_surface(extent, &viewport);
}

void test_display_origin(lib_console_backend *backend)
{
    lib_win32_coord origin = {0, 0};
    lib_test_assert(lib_win32_set_console_cursor_position(backend->output, origin));
    lib_test_assert(lib_win32_get_console_screen_buffer_info(backend->output, &extent_before));
}

void test_display_repair(lib_console_backend *backend, const lib_console_text_frame *frame,
    lib_i32 round, lib_bool resize_fault)
{
    lib_win32_console_screen_buffer_info actual;
    if (round != 0 && extent_before.srWindow.Right - extent_before.srWindow.Left + 1 >= 80 &&
            extent_before.srWindow.Bottom - extent_before.srWindow.Top + 1 >= 25) {
        /* No ensure, viewport adjustment or rewrite may precede this read. */
        expect_raw_frame(backend->output, frame);
        lib_test_assert(lib_win32_get_console_screen_buffer_info(backend->output, &actual));
        lib_test_assert(actual.dwCursorPosition.X==7 && actual.dwCursorPosition.Y==8);
    }
    /* Deliberate test resize and subsequent frame repair are separate. */
    set_supported_viewport(backend->output, &viewport);
    if (round == 0 && resize_fault) {
        display_probe.fail_resize = 1;
        lib_test_assert(!lib_console_ensure_text_surface(backend, 80u, 25u, &actual.dwCursorPosition));
        lib_test_assert(display_probe.fail_resize == 0);
        display_probe.ignore_resize = 1;
        lib_test_assert(!lib_console_ensure_text_surface(backend, 80u, 25u, &actual.dwCursorPosition));
        lib_test_assert(display_probe.ignore_resize == 0);
    }
    {
        lib_win32_console_screen_buffer_info raw_before;
        lib_test_assert(lib_win32_get_console_screen_buffer_info(backend->output, &raw_before));
        lib_test_assert(lib_console_ensure_text_surface(backend, 80u, 25u, &actual.dwCursorPosition));
        lib_test_assert(lib_win32_get_console_screen_buffer_info(backend->output, &actual));
        lib_test_assert(lib_memory_compare(&actual.srWindow, &raw_before.srWindow,
            sizeof(actual.srWindow)) == 0);
        lib_test_assert(actual.dwSize.X >= 80 && actual.dwSize.Y >= 25);
        lib_test_assert(actual.dwSize.X >= raw_before.dwSize.X);
        lib_test_assert(actual.dwSize.Y >= raw_before.dwSize.Y);
    }
}

void test_display_check_frame(lib_console_backend *backend, const lib_console_text_frame *frame)
{ expect_raw_frame(backend->output, frame); }

void test_display_check_extent(lib_console_backend *backend, lib_i16 columns, lib_i16 rows, lib_i32 round)
{
    lib_win32_console_screen_buffer_info actual, before = extent_before;
    lib_test_assert(lib_win32_get_console_screen_buffer_info(backend->output, &actual));
    if (actual.dwSize.X != before.dwSize.X || actual.dwSize.Y != before.dwSize.Y)
        lib_c_fprintf(lib_c_stderr, "extent %d,%d round %d: restored %d,%d expected %d,%d\n",
            columns, rows, round, actual.dwSize.X, actual.dwSize.Y, before.dwSize.X, before.dwSize.Y);
    lib_test_assert(actual.dwSize.X == before.dwSize.X && actual.dwSize.Y == before.dwSize.Y);
    if (lib_memory_compare(&actual.srWindow, &before.srWindow, sizeof(actual.srWindow)) != 0)
        lib_c_fprintf(lib_c_stderr, "viewport %d,%d round %d: %d,%d,%d,%d expected %d,%d,%d,%d\n",
            columns, rows, round, actual.srWindow.Left, actual.srWindow.Top,
            actual.srWindow.Right, actual.srWindow.Bottom, before.srWindow.Left,
            before.srWindow.Top, before.srWindow.Right, before.srWindow.Bottom);
    lib_test_assert(lib_memory_compare(&actual.srWindow, &before.srWindow, sizeof(actual.srWindow)) == 0);
}

void test_display_arm(void)
{
    frame_drawn=lib_win32_create_event_a(LIB_NULL,LIB_WIN32_FALSE,LIB_WIN32_FALSE,LIB_NULL);
    lib_test_assert(frame_drawn != LIB_NULL);
}

void test_display_read(lib_console_backend *backend)
{
    lib_win32_coord origin = {0,0}, size = {80,25};
    lib_win32_small_rect region;
    lib_win32_char_info cells[80*25];
    lib_test_assert(lib_win32_wait_for_single_object(frame_drawn,5000u)==LIB_WIN32_WAIT_OBJECT_0);
    lib_console_backend_lock_output(backend);
    region=(lib_win32_small_rect){0,0,79,24};
    lib_test_assert(lib_win32_read_console_output_w(backend->output,cells,size,origin,&region));
    lib_test_assert(region.Right==79 && region.Bottom==24);
    for (lib_u32 i=0;i<2000u;++i) {
        lib_test_assert(cells[i].Char.UnicodeChar==(lib_u16)('A'+i%26u));
        lib_test_assert(cells[i].Attributes==0x1eu);
    }
    lib_win32_console_screen_buffer_info actual;
    lib_test_assert(lib_win32_get_console_screen_buffer_info(backend->output,&actual));
    lib_test_assert(actual.dwCursorPosition.X==7 && actual.dwCursorPosition.Y==8);
    lib_console_backend_unlock_output(backend);
}

void test_display_shutdown(void)
{
    lib_win32_close_handle(frame_drawn);
    frame_drawn = LIB_NULL;
    lib_test_assert(lib_win32_free_console());
}

/* Only this fixture owns CONIN$. Its reader double never drains the queue. */
void test_display_submit(lib_console_backend *backend, lib_u16 unit)
{
    lib_win32_key_event_record key = {0};
    key.bKeyDown = LIB_WIN32_TRUE;
    key.wVirtualKeyCode = ' ';
    key.wVirtualScanCode = 0x39;
    key.wRepeatCount = 3;
    key.uChar.UnicodeChar = unit;
    lib_test_assert(lib_console_emit_key(backend, &key) == LIB_STATUS_OK);
}
static void queue_key(lib_win32_handle input, char key)
{
    lib_win32_input_record record = { .EventType = LIB_WIN32_KEY_EVENT };
    lib_win32_dword written;
    record.Event.KeyEvent.bKeyDown = LIB_WIN32_TRUE;
    record.Event.KeyEvent.wRepeatCount = 1;
    record.Event.KeyEvent.wVirtualKeyCode = key;
    record.Event.KeyEvent.uChar.AsciiChar = key;
    lib_test_assert(lib_win32_write_console_input_a(input, &record, 1, &written) && written == 1);
}

static void expect_clean_input(lib_win32_handle input)
{
    lib_win32_input_record record;
    lib_win32_dword count;
    queue_key(input, 'N');
    do {
        lib_test_assert(lib_win32_read_console_input_w(input, &record, 1, &count) && count == 1);
    } while (record.EventType != LIB_WIN32_KEY_EVENT);
    lib_test_assert(record.Event.KeyEvent.wVirtualKeyCode == 'N');
}

static void on_retired(void *input, const lib_console_event *event)
{
    lib_test_assert(event->kind == LIB_CONSOLE_EVENT_INPUT_RESET);
    expect_clean_input(input);
    queue_key(input, 'G'); /* Arrives after retirement but before activation. */
}

void test_display_begin_input(lib_console_backend *backend, lib_console *old)
{
    lib_console_set_event_sink(old, on_retired, backend->input);
    queue_key(backend->input, 'O');
}

void test_display_end_input(lib_console_backend *backend, lib_console *old)
{
    lib_console_set_event_sink(old, LIB_NULL, LIB_NULL);
    expect_clean_input(backend->input);
}

void test_display_open(void)
{
    test_display_focus();
    /* FreeConsole only detaches this test process, never its parent. */
    (void)lib_win32_free_console(); /* An attached pseudoconsole need not have an lib_win32_hwnd. */
    lib_test_assert(lib_win32_alloc_console());
    hide_owned_console();
}

lib_u32 test_display_handle_count(void)
{
    lib_win32_dword count;
    lib_test_assert(lib_win32_get_process_handle_count(lib_win32_get_current_process(), &count));
    return count;
}

void test_display_history(lib_console_backend *backend)
{
    lib_win32_console_screen_buffer_info surface;
    lib_win32_dword written;
    lib_win32_coord origin = {0, 0};
    lib_win32_console_cursor_info cursor = {25, LIB_WIN32_TRUE};
    lib_test_assert(lib_win32_get_console_screen_buffer_info(backend->output, &surface));
    lib_win32_dword count = (lib_win32_dword)surface.dwSize.X * surface.dwSize.Y;
    lib_test_assert(lib_win32_fill_console_output_character_w(backend->output, L' ', count, origin, &written));
    lib_test_assert(written == count);
    lib_test_assert(lib_win32_set_console_cursor_position(backend->output, origin));
    lib_test_assert(lib_win32_set_console_cursor_info(backend->output, &cursor));
    {
        lib_win32_coord marker = {surface.dwSize.X - 12, surface.dwSize.Y - 2};
        lib_test_assert(marker.X >= 0 && marker.Y >= 0);
        lib_test_assert(lib_win32_write_console_output_character_a(backend->output, "wide history", 12, marker, &written));
        lib_test_assert(written == 12);
    }
}

void test_display_save(test_display_slot slot)
{ snapshot(&saved[slot]); }

void test_display_expect(test_display_slot slot)
{ expect_display(&saved[slot]); }

void test_display_fit(lib_console_text_frame *frame)
{
    const display_snapshot *before = &saved[DISPLAY_BEFORE];
    if (before->columns < 80) frame->columns = (lib_u32)before->columns;
    if (before->rows < 25) frame->rows = (lib_u32)before->rows;
}

void test_display_check_raw(lib_bool hidden)
{
    const display_snapshot *raw = &saved[DISPLAY_RAW];
    lib_test_assert(raw->cells[0].Char.UnicodeChar == '#');
    if (hidden) lib_test_assert(!raw->cursor.bVisible);
}

void test_display_check_stream(void)
{
    const display_snapshot *before = &saved[DISPLAY_BEFORE], *after = &saved[DISPLAY_AFTER];
    /* "Monitor> " is nine cells wide; the cursor is the next cell. */
    lib_test_assert(after->info.dwCursorPosition.X == 9);
    lib_test_assert(after->info.dwCursorPosition.Y == before->info.dwCursorPosition.Y + 2);
    {
        lib_i16 row = before->info.dwCursorPosition.Y - after->info.srWindow.Top;

        for (lib_i16 x = 2; x < after->columns; ++x)
            lib_test_assert(after->cells[row * after->columns + x].Char.UnicodeChar == ' ');
    }
}

void test_display_check_clear(lib_i16 old_columns, lib_i16 old_rows)
{
    const display_snapshot *raw_display = &saved[DISPLAY_RAW];
    for (lib_i16 y = 0; y < raw_display->rows && y < old_rows; ++y)
        for (lib_i16 x = 0; x < raw_display->columns && x < old_columns; ++x)
            lib_test_assert(raw_display->cells[y * raw_display->columns + x].Char.UnicodeChar ==
                (x == 0 && y == 0 ? '#' : ' '));
}
