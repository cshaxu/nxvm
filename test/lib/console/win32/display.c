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

static lib_win32_handle lib_console_win32_test_frame_drawn;

lib_console_test_display_probe_state lib_console_test_display_probe;
static lib_win32_bool LIB_WIN32_WINAPI lib_console_win32_test_set_frame_cursor(lib_win32_handle output,
    const lib_win32_console_cursor_info *cursor)
{
    lib_win32_bool result = lib_win32_set_console_cursor_info(output, cursor);
    if (result && lib_console_win32_test_frame_drawn != LIB_NULL) lib_win32_set_event(lib_console_win32_test_frame_drawn);
    return result;
}
#undef lib_win32_set_console_cursor_info
#define lib_win32_set_console_cursor_info lib_console_win32_test_set_frame_cursor

lib_status lib_console_test_display_create_mutex(lib_base_sync_mutex **out)
{
    if (++lib_console_test_display_probe.mutex_creates == lib_console_test_display_probe.fail_mutex) { *out = LIB_NULL; return LIB_STATUS_NO_MEMORY; }
    lib_status status = lib_base_sync_mutex_create(out);
    if (status == LIB_STATUS_OK) ++lib_console_test_display_probe.live_mutexes;
    return status;
}
void lib_console_test_display_destroy_mutex(lib_base_sync_mutex *mutex)
{
    if (mutex != LIB_NULL) { lib_test_assert(lib_console_test_display_probe.live_mutexes); --lib_console_test_display_probe.live_mutexes; }
    lib_base_sync_mutex_destroy(mutex);
}

/* Native display I/O, deterministic reader/startup failures. The test owns a
 * hidden Console; it never changes the developer's Console or its input. */
static lib_win32_bool LIB_WIN32_WINAPI lib_console_win32_test_resize_buffer(lib_win32_handle output, lib_win32_coord size)
{
    if (lib_console_test_display_probe.fail_resize) { lib_console_test_display_probe.fail_resize = 0; return LIB_WIN32_FALSE; }
    if (lib_console_test_display_probe.ignore_resize) { lib_console_test_display_probe.ignore_resize = 0; return LIB_WIN32_TRUE; }
    return lib_win32_set_console_screen_buffer_size(output, size);
}
static lib_win32_bool LIB_WIN32_WINAPI lib_console_win32_test_query_display(lib_win32_handle output, lib_win32_console_screen_buffer_infoex *info)
{
    if (lib_console_test_display_probe.fail_query) { lib_console_test_display_probe.fail_query = 0; return LIB_WIN32_FALSE; }
    return lib_win32_get_console_screen_buffer_info_ex(output, info);
}
static lib_win32_bool LIB_WIN32_WINAPI lib_console_win32_test_restore_display(lib_win32_handle output, lib_win32_console_screen_buffer_infoex *info)
{
    if (lib_console_test_display_probe.fail_restore) { lib_console_test_display_probe.fail_restore = 0; return LIB_WIN32_FALSE; }
    return lib_win32_set_console_screen_buffer_info_ex(output, info);
}
static lib_win32_handle LIB_WIN32_WINAPI lib_console_win32_test_allocate_screen(lib_win32_dword access, lib_win32_dword share,
    const lib_win32_security_attributes *security, lib_win32_dword flags, lib_win32_lpvoid reserved)
{
    if (lib_console_test_display_probe.fail_allocate) { lib_console_test_display_probe.fail_allocate = 0; return LIB_WIN32_INVALID_HANDLE_VALUE; }
    return lib_win32_create_console_screen_buffer(access, share, security, flags, reserved);
}
static lib_win32_bool LIB_WIN32_WINAPI lib_console_win32_test_select_screen(lib_win32_handle output)
{
    if (lib_console_test_display_probe.fail_select) { lib_console_test_display_probe.fail_select = 0; return LIB_WIN32_FALSE; }
    return lib_win32_set_console_active_screen_buffer(output);
}
static lib_win32_handle LIB_WIN32_WINAPI lib_console_win32_test_start_reader(lib_win32_lpsecurity_attributes attributes, lib_win32_size_t size,
    lib_win32_thread_start_routine entry, lib_win32_lpvoid arg, lib_win32_dword flags, lib_win32_lpdword id)
{
    (void)attributes; (void)size; (void)entry; (void)arg; (void)flags; (void)id;
    if (lib_console_test_display_probe.fail_reader) { lib_console_test_display_probe.fail_reader = 0; return LIB_NULL; }
    return lib_win32_create_event_a(LIB_NULL, LIB_WIN32_TRUE, LIB_WIN32_TRUE, LIB_NULL);
}
/* Record the exact host sequence without activating a desktop window. */
static void lib_console_win32_test_hide_owned_console(void)
{ lib_win32_show_window(lib_win32_get_console_window(), LIB_WIN32_SW_HIDE); }
static lib_win32_hwnd lib_console_win32_test_focus_window;
static lib_win32_bool lib_console_win32_test_minimized, lib_console_win32_test_accepted;
static const char *lib_console_win32_test_focus_steps = "";

static void lib_console_win32_test_focus_step(lib_win32_hwnd window, char step)
{
    lib_test_assert(window == lib_console_win32_test_focus_window && *lib_console_win32_test_focus_steps == step);
    ++lib_console_win32_test_focus_steps;
}
#undef lib_win32_create_console_screen_buffer
#define lib_win32_create_console_screen_buffer lib_console_win32_test_allocate_screen
#undef lib_win32_set_console_active_screen_buffer
#define lib_win32_set_console_active_screen_buffer lib_console_win32_test_select_screen
#undef lib_win32_create_thread
#define lib_win32_create_thread lib_console_win32_test_start_reader
#undef lib_win32_get_console_window
#define lib_win32_get_console_window() (lib_console_win32_test_focus_step(lib_console_win32_test_focus_window, 'W'), lib_console_win32_test_focus_window)
#undef lib_win32_is_iconic
#define lib_win32_is_iconic(w) (lib_console_win32_test_focus_step(w, 'I'), lib_console_win32_test_minimized)
#undef lib_win32_show_window
#define lib_win32_show_window(w, cmd) (lib_console_win32_test_focus_step(w, (cmd) == LIB_WIN32_SW_RESTORE ? 'R' : '?'), lib_console_win32_test_accepted)
#undef lib_win32_set_foreground_window
#define lib_win32_set_foreground_window(w) (lib_console_win32_test_focus_step(w, 'F'), lib_console_win32_test_accepted)
#undef lib_win32_set_active_window
#define lib_win32_set_active_window(w) (lib_console_win32_test_focus_step(w, 'A'), lib_console_win32_test_accepted ? (w) : LIB_NULL)
#undef lib_win32_set_focus
#define lib_win32_set_focus(w) (lib_console_win32_test_focus_step(w, 'K'), lib_console_win32_test_accepted ? (w) : LIB_NULL)
#undef lib_win32_get_console_screen_buffer_info_ex
#define lib_win32_get_console_screen_buffer_info_ex lib_console_win32_test_query_display
#undef lib_win32_set_console_screen_buffer_info_ex
#define lib_win32_set_console_screen_buffer_info_ex lib_console_win32_test_restore_display
#undef lib_win32_set_console_screen_buffer_size
#define lib_win32_set_console_screen_buffer_size lib_console_win32_test_resize_buffer
#define lib_base_sync_mutex_create lib_console_test_display_create_mutex
#define lib_base_sync_mutex_destroy lib_console_test_display_destroy_mutex
#include "lib/console/win32/reader.c"
#include "lib/console/win32/output.c"
#include "lib/console/win32/console.c"

static void lib_console_win32_test_expect_focus(const char *steps)
{
    lib_console_win32_test_focus_steps = steps;
    lib_console_request_focus();
    lib_test_assert(!*lib_console_win32_test_focus_steps);
}

static void lib_console_win32_test_display_focus(void)
{
    lib_console_win32_test_expect_focus("W");
    lib_console_win32_test_focus_window = (lib_win32_hwnd)&lib_console_win32_test_focus_window;
    lib_console_win32_test_accepted = LIB_WIN32_TRUE;
    lib_console_win32_test_expect_focus("WIFAK");
    lib_console_win32_test_minimized = LIB_WIN32_TRUE;
    lib_console_win32_test_expect_focus("WIRFAK");
    lib_console_win32_test_minimized = lib_console_win32_test_accepted = LIB_WIN32_FALSE;
    lib_console_win32_test_expect_focus("WIFAK");
}

/* A Console buffer can be wider or taller than the native window which its
 * current font and display can show. Keep the requested viewport shape where
 * possible, but make every test setup legal for the host that runs it. */
static void lib_console_win32_test_set_supported_viewport(lib_win32_handle output, lib_win32_small_rect *viewport)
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

static lib_win32_handle lib_console_win32_test_open_console_output(void)
{
    lib_win32_handle output = lib_win32_create_file_a("CONOUT$",
        LIB_WIN32_GENERIC_READ | LIB_WIN32_GENERIC_WRITE,
        LIB_WIN32_FILE_SHARE_READ | LIB_WIN32_FILE_SHARE_WRITE, LIB_NULL,
        LIB_WIN32_OPEN_EXISTING, 0, LIB_NULL);
    lib_test_assert(output != LIB_WIN32_INVALID_HANDLE_VALUE);
    return output;
}

static void lib_console_win32_test_prepare_output_surface(lib_win32_coord size,
    lib_win32_small_rect *viewport)
{
    lib_win32_handle output = lib_console_win32_test_open_console_output();
    lib_win32_small_rect initial = { 0, 0, 19, 9 };

    lib_console_win32_test_set_supported_viewport(output, &initial);
    lib_test_assert(lib_win32_set_console_screen_buffer_size(output, size));
    lib_console_win32_test_set_supported_viewport(output, viewport);
    lib_test_assert(lib_win32_close_handle(output));
}

typedef struct lib_console_win32_test_display_snapshot {
    lib_win32_console_screen_buffer_infoex info;
    lib_win32_console_cursor_info cursor;
    lib_win32_dword mode;
    lib_i16 columns;
    lib_i16 rows;
    lib_win32_char_info cells[120 * 30];
} lib_console_win32_test_display_snapshot;

static void lib_console_win32_test_snapshot(lib_console_win32_test_display_snapshot *s)
{
    lib_win32_handle output = lib_console_win32_test_open_console_output();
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

static void lib_console_win32_test_expect_display(const lib_console_win32_test_display_snapshot *expected)
{
    lib_console_win32_test_display_snapshot actual;
    lib_console_win32_test_display_snapshot normalized;
    lib_size cells;
    static lib_u32 checkpoint;

    lib_console_win32_test_snapshot(&actual);
    normalized = *expected;
    /* A Console host may reduce its visible maximum while keeping the saved
     * backing buffer and display metadata intact.  Restore must preserve every
     * visible cell that the current native geometry can expose; it cannot make
     * an unavailable physical row visible. */
    normalized.info.dwMaximumWindowSize = actual.info.dwMaximumWindowSize;
    lib_test_assert(lib_console_win32_fit_viewport(&normalized.info.srWindow,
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

static void lib_console_win32_test_expect_raw_frame(lib_win32_handle output, const lib_console_text_frame *frame)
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

static lib_console_win32_test_display_snapshot lib_console_win32_test_saved[3];
static lib_win32_console_screen_buffer_info lib_console_win32_test_extent_before;
static lib_win32_small_rect lib_console_win32_test_viewport;

void lib_console_test_display_prepare(lib_i16 columns, lib_i16 rows, lib_i32 scrolled)
{
    lib_win32_coord extent = {columns, rows};
    lib_console_win32_test_viewport = (lib_win32_small_rect){0, 0, 19, 9};
    lib_console_win32_test_viewport.Right = scrolled == 2 ? 19 : columns - 1;
    lib_console_win32_test_viewport.Bottom = scrolled == 2 ? 9 : rows < 30 ? rows - 1 : 29;
    if (scrolled == 1) {
        lib_console_win32_test_viewport.Top = 2; lib_console_win32_test_viewport.Bottom += 2;
    }
    lib_console_win32_test_prepare_output_surface(extent, &lib_console_win32_test_viewport);
}

void lib_console_test_display_origin(lib_console_backend *backend)
{
    lib_win32_coord origin = {0, 0};
    lib_test_assert(lib_win32_set_console_cursor_position(backend->output, origin));
    lib_test_assert(lib_win32_get_console_screen_buffer_info(backend->output, &lib_console_win32_test_extent_before));
}

void lib_console_test_display_repair(lib_console_backend *backend, const lib_console_text_frame *frame,
    lib_i32 round, lib_bool resize_fault)
{
    lib_win32_console_screen_buffer_info actual;
    if (round != 0 && lib_console_win32_test_extent_before.srWindow.Right - lib_console_win32_test_extent_before.srWindow.Left + 1 >= 80 &&
            lib_console_win32_test_extent_before.srWindow.Bottom - lib_console_win32_test_extent_before.srWindow.Top + 1 >= 25) {
        /* No ensure, viewport adjustment or rewrite may precede this read. */
        lib_console_win32_test_expect_raw_frame(backend->output, frame);
        lib_test_assert(lib_win32_get_console_screen_buffer_info(backend->output, &actual));
        lib_test_assert(actual.dwCursorPosition.X==7 && actual.dwCursorPosition.Y==8);
    }
    /* Deliberate test resize and subsequent frame repair are separate. */
    lib_console_win32_test_set_supported_viewport(backend->output, &lib_console_win32_test_viewport);
    if (round == 0 && resize_fault) {
        lib_console_test_display_probe.fail_resize = 1;
        lib_test_assert(!lib_console_win32_ensure_text_surface(backend, 80u, 25u, &actual.dwCursorPosition));
        lib_test_assert(lib_console_test_display_probe.fail_resize == 0);
        lib_console_test_display_probe.ignore_resize = 1;
        lib_test_assert(!lib_console_win32_ensure_text_surface(backend, 80u, 25u, &actual.dwCursorPosition));
        lib_test_assert(lib_console_test_display_probe.ignore_resize == 0);
    }
    {
        lib_win32_console_screen_buffer_info raw_before;
        lib_test_assert(lib_win32_get_console_screen_buffer_info(backend->output, &raw_before));
        lib_test_assert(lib_console_win32_ensure_text_surface(backend, 80u, 25u, &actual.dwCursorPosition));
        lib_test_assert(lib_win32_get_console_screen_buffer_info(backend->output, &actual));
        lib_test_assert(lib_memory_compare(&actual.srWindow, &raw_before.srWindow,
            sizeof(actual.srWindow)) == 0);
        lib_test_assert(actual.dwSize.X >= 80 && actual.dwSize.Y >= 25);
        lib_test_assert(actual.dwSize.X >= raw_before.dwSize.X);
        lib_test_assert(actual.dwSize.Y >= raw_before.dwSize.Y);
    }
}

void lib_console_test_display_check_frame(lib_console_backend *backend, const lib_console_text_frame *frame)
{ lib_console_win32_test_expect_raw_frame(backend->output, frame); }

void lib_console_test_display_check_extent(lib_console_backend *backend, lib_i16 columns, lib_i16 rows, lib_i32 round)
{
    lib_win32_console_screen_buffer_info actual, before = lib_console_win32_test_extent_before;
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

void lib_console_test_display_arm(void)
{
    lib_console_win32_test_frame_drawn=lib_win32_create_event_a(LIB_NULL,LIB_WIN32_FALSE,LIB_WIN32_FALSE,LIB_NULL);
    lib_test_assert(lib_console_win32_test_frame_drawn != LIB_NULL);
}

void lib_console_test_display_read(lib_console_backend *backend)
{
    lib_win32_coord origin = {0,0}, size = {80,25};
    lib_win32_small_rect region;
    lib_win32_char_info cells[80*25];
    lib_test_assert(lib_win32_wait_for_single_object(lib_console_win32_test_frame_drawn,5000u)==LIB_WIN32_WAIT_OBJECT_0);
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

void lib_console_test_display_shutdown(void)
{
    lib_win32_close_handle(lib_console_win32_test_frame_drawn);
    lib_console_win32_test_frame_drawn = LIB_NULL;
    lib_test_assert(lib_win32_free_console());
}

/* Only this fixture owns CONIN$. Its reader double never drains the queue. */
void lib_console_test_display_submit(lib_console_backend *backend, lib_u16 unit)
{
    lib_win32_key_event_record key = {0};
    key.bKeyDown = LIB_WIN32_TRUE;
    key.wVirtualKeyCode = ' ';
    key.wVirtualScanCode = 0x39;
    key.wRepeatCount = 3;
    key.uChar.UnicodeChar = unit;
    lib_test_assert(lib_console_win32_emit_key(backend, &key) == LIB_STATUS_OK);
}
static void lib_console_win32_test_queue_key(lib_win32_handle input, char key)
{
    lib_win32_input_record record = { .EventType = LIB_WIN32_KEY_EVENT };
    lib_win32_dword written;
    record.Event.KeyEvent.bKeyDown = LIB_WIN32_TRUE;
    record.Event.KeyEvent.wRepeatCount = 1;
    record.Event.KeyEvent.wVirtualKeyCode = key;
    record.Event.KeyEvent.uChar.AsciiChar = key;
    lib_test_assert(lib_win32_write_console_input_a(input, &record, 1, &written) && written == 1);
}

static void lib_console_win32_test_expect_clean_input(lib_win32_handle input)
{
    lib_win32_input_record record;
    lib_win32_dword count;
    lib_console_win32_test_queue_key(input, 'N');
    do {
        lib_test_assert(lib_win32_read_console_input_w(input, &record, 1, &count) && count == 1);
    } while (record.EventType != LIB_WIN32_KEY_EVENT);
    lib_test_assert(record.Event.KeyEvent.wVirtualKeyCode == 'N');
}

static void lib_console_win32_test_on_retired(void *input, const lib_console_event *event)
{
    lib_test_assert(event->kind == LIB_CONSOLE_EVENT_INPUT_RESET);
    lib_console_win32_test_expect_clean_input(input);
    lib_console_win32_test_queue_key(input, 'G'); /* Arrives after retirement but before activation. */
}

void lib_console_test_display_begin_input(lib_console_backend *backend, lib_console *old)
{
    lib_console_set_event_sink(old, lib_console_win32_test_on_retired, backend->input);
    lib_console_win32_test_queue_key(backend->input, 'O');
}

void lib_console_test_display_end_input(lib_console_backend *backend, lib_console *old)
{
    lib_console_set_event_sink(old, LIB_NULL, LIB_NULL);
    lib_console_win32_test_expect_clean_input(backend->input);
}

void lib_console_test_display_open(void)
{
    lib_console_win32_test_display_focus();
    /* FreeConsole only detaches this test process, never its parent. */
    (void)lib_win32_free_console(); /* An attached pseudoconsole need not have an lib_win32_hwnd. */
    lib_test_assert(lib_win32_alloc_console());
    lib_console_win32_test_hide_owned_console();
}

lib_u32 lib_console_test_display_handle_count(void)
{
    lib_win32_dword count;
    lib_test_assert(lib_win32_get_process_handle_count(lib_win32_get_current_process(), &count));
    return count;
}

void lib_console_test_display_history(lib_console_backend *backend)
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

void lib_console_test_display_save(lib_console_test_display_slot slot)
{ lib_console_win32_test_snapshot(&lib_console_win32_test_saved[slot]); }

void lib_console_test_display_expect(lib_console_test_display_slot slot)
{ lib_console_win32_test_expect_display(&lib_console_win32_test_saved[slot]); }

void lib_console_test_display_fit(lib_console_text_frame *frame)
{
    const lib_console_win32_test_display_snapshot *before = &lib_console_win32_test_saved[LIB_CONSOLE_TEST_DISPLAY_BEFORE];
    if (before->columns < 80) frame->columns = (lib_u32)before->columns;
    if (before->rows < 25) frame->rows = (lib_u32)before->rows;
}

void lib_console_test_display_check_raw(lib_bool hidden)
{
    const lib_console_win32_test_display_snapshot *raw = &lib_console_win32_test_saved[LIB_CONSOLE_TEST_DISPLAY_RAW];
    lib_test_assert(raw->cells[0].Char.UnicodeChar == '#');
    if (hidden) lib_test_assert(!raw->cursor.bVisible);
}

void lib_console_test_display_check_stream(void)
{
    const lib_console_win32_test_display_snapshot *before = &lib_console_win32_test_saved[LIB_CONSOLE_TEST_DISPLAY_BEFORE], *after = &lib_console_win32_test_saved[LIB_CONSOLE_TEST_DISPLAY_AFTER];
    /* "Monitor> " is nine cells wide; the cursor is the next cell. */
    lib_test_assert(after->info.dwCursorPosition.X == 9);
    lib_test_assert(after->info.dwCursorPosition.Y == before->info.dwCursorPosition.Y + 2);
    {
        lib_i16 row = before->info.dwCursorPosition.Y - after->info.srWindow.Top;

        for (lib_i16 x = 2; x < after->columns; ++x)
            lib_test_assert(after->cells[row * after->columns + x].Char.UnicodeChar == ' ');
    }
}

void lib_console_test_display_check_clear(lib_i16 old_columns, lib_i16 old_rows)
{
    const lib_console_win32_test_display_snapshot *raw_display = &lib_console_win32_test_saved[LIB_CONSOLE_TEST_DISPLAY_RAW];
    for (lib_i16 y = 0; y < raw_display->rows && y < old_rows; ++y)
        for (lib_i16 x = 0; x < raw_display->columns && x < old_columns; ++x)
            lib_test_assert(raw_display->cells[y * raw_display->columns + x].Char.UnicodeChar ==
                (x == 0 && y == 0 ? '#' : ' '));
}
