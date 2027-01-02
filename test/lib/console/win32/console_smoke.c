#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/atomic_interface.h"
#include "lib/types/test_interface.h"
#include "lib/types/os_scalar_interface.h"
#include "lib/types/os_file_interface.h"
#include "lib/types/os_console_interface.h"
#include "lib/types/os_sync_interface.h"
#include "lib/console/binding_interface.h"

static const lib_win32_wchar *lib_console_win32_test_input;
static lib_u32 lib_console_win32_test_chunk = 7, lib_console_win32_test_reads, lib_console_win32_test_cancel_at;
static lib_win32_handle lib_console_win32_test_stop;
static lib_win32_bool LIB_WIN32_WINAPI lib_console_win32_test_read_chunk(lib_win32_handle h, lib_win32_lpvoid bytes, lib_win32_dword capacity, lib_win32_lpdword count, lib_win32_lpvoid p)
{
    lib_u32 n = 0;
    (void)h; (void)p;
    while (lib_console_win32_test_input[n] && n < capacity && n < lib_console_win32_test_chunk) {
        ((lib_win32_wchar *)bytes)[n] = lib_console_win32_test_input[n];
        if (lib_console_win32_test_input[n++] == '\n') break;
    }
    lib_console_win32_test_input += n; *count = n;
    if (++lib_console_win32_test_reads == lib_console_win32_test_cancel_at) lib_win32_set_event(lib_console_win32_test_stop);
    return LIB_WIN32_TRUE;
}
static lib_u32 lib_console_win32_test_palette_attempts, lib_console_win32_test_palette_sets, lib_console_win32_test_writes;
static lib_i32 lib_console_win32_test_partial_write;
static lib_i32 lib_console_win32_test_text_result=1;
static lib_win32_dword lib_console_win32_test_text_written=1;
static lib_win32_wchar lib_console_win32_test_captured_text[32];
static lib_u32 lib_console_win32_test_text_calls, lib_console_win32_test_text_units;
static lib_win32_bool LIB_WIN32_WINAPI lib_console_win32_test_text_write(lib_win32_handle h,lib_win32_lpcvoid text,lib_win32_dword n,lib_win32_lpdword written,lib_win32_lpvoid r)
{
    (void)h;(void)r; ++lib_console_win32_test_text_calls; lib_console_win32_test_text_units=n;
    lib_test_assert(n<=32u);
    lib_memory_copy(lib_console_win32_test_captured_text,text,n*sizeof(*lib_console_win32_test_captured_text));
    *written=n==0 ? 0 : lib_console_win32_test_text_written;return lib_console_win32_test_text_result;
}
static lib_i32 lib_console_win32_test_palette_query_ok, lib_console_win32_test_palette_set_ok, lib_console_win32_test_cursor_ok = 1;
static lib_win32_wchar lib_console_win32_test_first_cell;
static lib_win32_word lib_console_win32_test_first_attribute;
static lib_win32_char_info lib_console_win32_test_captured_cells[80u * 50u];
static lib_win32_small_rect lib_console_win32_test_captured_region;
static lib_win32_coord lib_console_win32_test_buffer_size={80,30};
static lib_win32_small_rect lib_console_win32_test_viewport={0,0,79,29};
static lib_win32_coord lib_console_win32_test_native_cursor;
static lib_win32_coord lib_console_win32_test_viewport_limit;
static lib_bool lib_console_win32_test_limit_viewport, lib_console_win32_test_fail_viewport_set, lib_console_win32_test_viewport_resizes_buffer;
static lib_bool lib_console_win32_test_reject_resize, lib_console_win32_test_ignore_resize;
static lib_u32 lib_console_win32_test_resize_attempts;
static lib_win32_small_rect lib_console_win32_test_palette_metadata_window;
static lib_win32_coord lib_console_win32_test_palette_resize_size;
static lib_bool lib_console_win32_test_palette_metadata_received, lib_console_win32_test_palette_resize_after_set;
static lib_win32_bool LIB_WIN32_WINAPI lib_console_win32_test_screen_info(lib_win32_handle h, lib_win32_console_screen_buffer_info *p)
{
    (void)h;
    lib_memory_set(p, 0, sizeof(*p));
    p->dwSize=lib_console_win32_test_buffer_size;
    p->dwMaximumWindowSize=lib_console_win32_test_buffer_size;
    if (lib_console_win32_test_limit_viewport) {
        if (p->dwMaximumWindowSize.X>lib_console_win32_test_viewport_limit.X) p->dwMaximumWindowSize.X=lib_console_win32_test_viewport_limit.X;
        if (p->dwMaximumWindowSize.Y>lib_console_win32_test_viewport_limit.Y) p->dwMaximumWindowSize.Y=lib_console_win32_test_viewport_limit.Y;
    }
    p->srWindow=lib_console_win32_test_viewport;
    p->dwCursorPosition=lib_console_win32_test_native_cursor;
    return LIB_WIN32_TRUE;
}
static lib_win32_bool LIB_WIN32_WINAPI lib_console_win32_test_resize_buffer(lib_win32_handle h,lib_win32_coord size)
{ (void)h; ++lib_console_win32_test_resize_attempts; if(lib_console_win32_test_reject_resize) return LIB_WIN32_FALSE; if(!lib_console_win32_test_ignore_resize) lib_console_win32_test_buffer_size=size; return LIB_WIN32_TRUE; }
static lib_win32_bool LIB_WIN32_WINAPI lib_console_win32_test_palette_get(lib_win32_handle h, lib_win32_console_screen_buffer_infoex *p)
{ (void)h; ++lib_console_win32_test_palette_attempts; p->cbSize=sizeof(*p); p->dwSize=lib_console_win32_test_buffer_size; p->srWindow=lib_console_win32_test_viewport; return lib_console_win32_test_palette_query_ok; }
static lib_win32_bool LIB_WIN32_WINAPI lib_console_win32_test_palette_set(lib_win32_handle h, lib_win32_console_screen_buffer_infoex *p)
{
    (void)h;
    ++lib_console_win32_test_palette_sets;
    lib_console_win32_test_palette_metadata_window=p->srWindow;
    lib_console_win32_test_palette_metadata_received=LIB_TRUE;
    if (lib_console_win32_test_palette_set_ok)
        lib_console_win32_test_buffer_size=lib_console_win32_test_palette_resize_after_set ? lib_console_win32_test_palette_resize_size : p->dwSize;
    return lib_console_win32_test_palette_set_ok;
}
static lib_win32_bool LIB_WIN32_WINAPI lib_console_win32_test_viewport_set(lib_win32_handle h, lib_win32_bool absolute,
    const lib_win32_small_rect *next)
{
    (void)h; (void)absolute;
    if(lib_console_win32_test_fail_viewport_set) return LIB_WIN32_FALSE;
    lib_console_win32_test_viewport=*next;
    if (lib_console_win32_test_viewport_resizes_buffer)
        lib_console_win32_test_buffer_size=(lib_win32_coord){next->Right-next->Left+1,next->Bottom-next->Top+1};
    return LIB_WIN32_TRUE;
}
static lib_win32_bool LIB_WIN32_WINAPI lib_console_win32_test_write_cells(lib_win32_handle h, const lib_win32_char_info *p, lib_win32_coord a, lib_win32_coord b, lib_win32_small_rect *r)
{
    (void)h; (void)a; (void)b; ++lib_console_win32_test_writes; lib_console_win32_test_first_cell=p[0].Char.UnicodeChar;
    lib_console_win32_test_first_attribute=p[0].Attributes;
    lib_console_win32_test_captured_region=*r;
    lib_memory_copy(lib_console_win32_test_captured_cells,p,(lib_size)a.X*a.Y*sizeof(*p));
    if (r->Bottom>=lib_console_win32_test_buffer_size.Y) r->Bottom=lib_console_win32_test_buffer_size.Y-1;
    if (lib_console_win32_test_partial_write==1) r->Right=39;
    if (lib_console_win32_test_partial_write==2) r->Bottom=11;
    if (lib_console_win32_test_partial_write==3) r->Left=1;
    if (lib_console_win32_test_partial_write==4) r->Top=1;
    return lib_console_win32_test_partial_write!=5;
}
static lib_win32_console_cursor_info lib_console_win32_test_last_cursor;
static lib_win32_bool LIB_WIN32_WINAPI lib_console_win32_test_cursor_info(lib_win32_handle h, const lib_win32_console_cursor_info *p)
{ (void)h; lib_console_win32_test_last_cursor=*p; return lib_console_win32_test_cursor_ok; }
static lib_u32 lib_console_win32_test_cursor_positions;
static lib_win32_bool LIB_WIN32_WINAPI lib_console_win32_test_cursor_position(lib_win32_handle h, lib_win32_coord p)
{ (void)h; ++lib_console_win32_test_cursor_positions; if (lib_console_win32_test_cursor_ok) lib_console_win32_test_native_cursor=p; return lib_console_win32_test_cursor_ok; }
static lib_u32 lib_console_win32_test_readers_started, lib_console_win32_test_mode_sets;
static lib_win32_handle lib_console_win32_test_failed_close, lib_console_win32_test_closed_handles[4];
static lib_u32 lib_console_win32_test_close_count;
static lib_win32_bool LIB_WIN32_WINAPI lib_console_win32_test_close_handle(lib_win32_handle handle)
{
    if (lib_console_win32_test_failed_close != LIB_NULL) {
        lib_test_assert(lib_console_win32_test_close_count < 4u);
        lib_console_win32_test_closed_handles[lib_console_win32_test_close_count++] = handle;
        return handle != lib_console_win32_test_failed_close;
    }
    return lib_win32_close_handle(handle);
}
static lib_bool lib_console_win32_test_mode_query_ok=LIB_TRUE, lib_console_win32_test_underline_mode_ok=LIB_TRUE;
static lib_win32_dword lib_console_win32_test_output_flags, lib_console_win32_test_input_flags;
static lib_win32_bool LIB_WIN32_WINAPI lib_console_win32_test_get_mode(lib_win32_handle h, lib_win32_lpdword mode)
{ (void)h; *mode=lib_console_win32_test_input_flags; return lib_console_win32_test_mode_query_ok; }
static lib_win32_bool LIB_WIN32_WINAPI lib_console_win32_test_set_mode(lib_win32_handle h, lib_win32_dword mode)
{ (void)h; ++lib_console_win32_test_mode_sets; lib_console_win32_test_output_flags=mode; return !(mode & LIB_WIN32_ENABLE_LVB_GRID_WORLDWIDE) || lib_console_win32_test_underline_mode_ok; }
static lib_win32_bool LIB_WIN32_WINAPI lib_console_win32_test_flush_input(lib_win32_handle h) { (void)h; return LIB_WIN32_TRUE; }
static lib_win32_handle LIB_WIN32_WINAPI lib_console_win32_test_start_reader(lib_win32_lpsecurity_attributes a, lib_win32_size_t size,
    lib_win32_thread_start_routine entry, lib_win32_lpvoid arg, lib_win32_dword flags, lib_win32_lpdword id)
{
    (void)a; (void)size; (void)entry; (void)arg; (void)flags; (void)id;
    ++lib_console_win32_test_readers_started;
    return lib_win32_create_event_a(LIB_NULL, LIB_WIN32_TRUE, LIB_WIN32_TRUE, LIB_NULL); /* deterministic joined worker */
}
#undef lib_win32_create_thread
#define lib_win32_create_thread lib_console_win32_test_start_reader
#undef lib_win32_set_console_mode
#define lib_win32_set_console_mode lib_console_win32_test_set_mode
#undef lib_win32_get_console_mode
#define lib_win32_get_console_mode lib_console_win32_test_get_mode
#undef lib_win32_flush_console_input_buffer
#define lib_win32_flush_console_input_buffer lib_console_win32_test_flush_input
#undef lib_win32_read_console_w
#define lib_win32_read_console_w lib_console_win32_test_read_chunk
#undef lib_win32_write_console_w
#define lib_win32_write_console_w lib_console_win32_test_text_write
#undef lib_win32_get_console_screen_buffer_info
#define lib_win32_get_console_screen_buffer_info lib_console_win32_test_screen_info
#undef lib_win32_set_console_screen_buffer_size
#define lib_win32_set_console_screen_buffer_size lib_console_win32_test_resize_buffer
#undef lib_win32_get_console_screen_buffer_info_ex
#define lib_win32_get_console_screen_buffer_info_ex lib_console_win32_test_palette_get
#undef lib_win32_set_console_screen_buffer_info_ex
#define lib_win32_set_console_screen_buffer_info_ex lib_console_win32_test_palette_set
#undef lib_win32_set_console_window_info
#define lib_win32_set_console_window_info lib_console_win32_test_viewport_set
#undef lib_win32_write_console_output_w
#define lib_win32_write_console_output_w lib_console_win32_test_write_cells
#undef lib_win32_set_console_cursor_info
#define lib_win32_set_console_cursor_info lib_console_win32_test_cursor_info
#undef lib_win32_set_console_cursor_position
#define lib_win32_set_console_cursor_position lib_console_win32_test_cursor_position
#undef lib_win32_close_handle
#define lib_win32_close_handle lib_console_win32_test_close_handle
#include "lib/types/os_process_interface.h"
static lib_win32_startup_info lib_console_win32_test_startup;
static lib_win32_dword lib_console_win32_test_clients;
#undef lib_win32_get_startup_info_w
#define lib_win32_get_startup_info_w(info) (*(info) = lib_console_win32_test_startup)
#undef lib_win32_get_console_process_list
#define lib_win32_get_console_process_list(pid,n) (*(pid) = lib_win32_get_current_process_id(), lib_console_win32_test_clients)
#undef lib_win32_get_std_handle
#define lib_win32_get_std_handle(kind) ((lib_win32_handle)&lib_console_win32_test_startup)
#include "focus.h"
#include "lib/console/win32/reader.c"
#include "lib/console/win32/output.c"
#include "lib/console/win32/console.c"

static void lib_console_win32_test_expect_focus(const char *steps)
{
    lib_console_win32_test_focus_steps = steps;
    lib_console_request_focus();
    lib_test_assert(!*lib_console_win32_test_focus_steps);
}

static void lib_console_win32_test_standard_streams(void)
{
    lib_test_assert(lib_console_is_attached());
    lib_console_win32_test_mode_query_ok = LIB_FALSE;
    lib_test_assert(!lib_console_is_attached());
    lib_console_win32_test_mode_query_ok = LIB_TRUE;
    lib_console_win32_test_focus_steps = "WWWW";
    lib_console_win32_test_clients = 2;
    lib_test_assert(!lib_console_is_interactive_and_unshared());
    lib_console_win32_test_clients = 1;
    lib_console_win32_test_startup.dwFlags = LIB_WIN32_STARTF_USESHOWWINDOW;
    lib_test_assert(!lib_console_is_interactive_and_unshared());
    lib_console_win32_test_startup.dwFlags = 0;
    lib_test_assert(!lib_console_is_interactive_and_unshared());
    lib_console_win32_test_input_flags = LIB_WIN32_ENABLE_LINE_INPUT;
    lib_test_assert(lib_console_is_interactive_and_unshared());
    lib_console_win32_test_input_flags = 0;
    lib_console_win32_test_input = L"\r\n";
    lib_console_wait_line();
    lib_test_assert(!*lib_console_win32_test_input);
}

static void lib_console_win32_test_check_focus(void)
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

static lib_u32 lib_console_win32_test_delivered;
static lib_console_event lib_console_win32_test_received;
static void lib_console_win32_test_receive(void *p, const lib_console_event *event)
{ (void)p; lib_console_win32_test_received=*event; ++lib_console_win32_test_delivered; }
static void lib_console_win32_test_cooked_restore(void)
{
    lib_console_backend b={0};
    lib_console *c;
    lib_bool pending = LIB_FALSE;
    lib_test_assert(lib_console_create(&c)==LIB_STATUS_OK);
    lib_console_set_generation(c,1);
    lib_console_set_event_sink(c,lib_console_win32_test_receive,LIB_NULL);
    lib_test_assert(lib_console_backend_activate(&b,c,LIB_CONSOLE_COOKED_LINES,1,0)==0);
    lib_test_assert(!b.reader && !b.cooked_line_pending && lib_console_win32_test_readers_started==0);
    lib_console_win32_test_native_cursor=(lib_win32_coord){17,23}; lib_console_win32_test_cursor_positions=0u;
    lib_test_assert(lib_console_backend_request_cooked_line(&b)==0);
    lib_test_assert(b.reader && b.cooked_line_pending && lib_console_win32_test_readers_started==1 &&
        lib_console_win32_test_cursor_positions==0u && lib_console_win32_test_native_cursor.X==17 && lib_console_win32_test_native_cursor.Y==23);
    /* Cancellation preserves an unfinished request until join. */
    lib_console_win32_test_stop=b.stop_event; lib_console_win32_test_input=L"discarded\r\n"; lib_console_win32_test_reads=0; lib_console_win32_test_cancel_at=1;
    lib_console_win32_reader(&b); lib_console_win32_test_cancel_at=0;
    lib_test_assert(b.cooked_line_pending);
    lib_test_assert(lib_console_backend_deactivate(&b,&pending)==0 && pending);
    lib_test_assert(!b.reader && !b.cooked_line_pending);
    lib_test_assert(lib_console_backend_activate(&b,c,LIB_CONSOLE_COOKED_LINES,1,pending)==0);
    lib_test_assert(b.reader && b.cooked_line_pending && lib_console_win32_test_readers_started==2);
    lib_console_win32_test_input=L"complete\r\n";
    lib_console_win32_reader(&b);
    lib_test_assert(!b.cooked_line_pending);
    lib_test_assert(lib_console_backend_deactivate(&b,&pending)==0 && !pending);
    lib_test_assert(lib_console_backend_activate(&b,c,LIB_CONSOLE_COOKED_LINES,1,pending)==0);
    lib_test_assert(!b.reader && lib_console_win32_test_readers_started==2);
    lib_test_assert(lib_console_backend_deactivate(&b,&pending)==0 && !pending);
    lib_console_release(c);
}
static void lib_console_win32_test_check_display_restore(lib_win32_handle output)
{
    lib_win32_console_screen_buffer_infoex saved = { 0 };

    saved.cbSize = sizeof(saved);
    saved.dwSize = (lib_win32_coord){120,60};
    saved.srWindow = (lib_win32_small_rect){0,0,119,29};
    saved.dwCursorPosition = (lib_win32_coord){71,47};
    const lib_win32_coord limits[] = {{120,30}, {80,25}};
    lib_console_win32_test_limit_viewport = LIB_TRUE;
    lib_console_win32_test_palette_set_ok = 1;
    for (lib_size i = 0; i < sizeof(limits) / sizeof(limits[0]); ++i) {
        lib_console_win32_test_buffer_size = (lib_win32_coord){20,10};
        lib_console_win32_test_viewport = (lib_win32_small_rect){0,0,19,9};
        lib_console_win32_test_viewport_limit = limits[i];
        lib_console_win32_test_palette_metadata_received = LIB_FALSE;
        lib_console_win32_test_native_cursor = (lib_win32_coord){0,0};
        lib_console_win32_test_cursor_positions = 0u;
        lib_test_assert(lib_console_win32_apply_display(output, &saved, LIB_TRUE) == LIB_STATUS_OK);
        lib_test_assert(lib_console_win32_test_palette_metadata_received);
        lib_test_assert(lib_console_win32_test_cursor_positions == 1u && lib_console_win32_test_native_cursor.X == 71 && lib_console_win32_test_native_cursor.Y == 47);
        lib_test_assert(lib_console_win32_test_palette_metadata_window.Left == 0 && lib_console_win32_test_palette_metadata_window.Top == 0 &&
            lib_console_win32_test_palette_metadata_window.Right == 20 && lib_console_win32_test_palette_metadata_window.Bottom == 10);
        lib_test_assert(lib_console_win32_test_buffer_size.X == 120 && lib_console_win32_test_buffer_size.Y == 60);
        lib_test_assert(lib_console_win32_test_viewport.Left == 0 && lib_console_win32_test_viewport.Top == 0 &&
            lib_console_win32_test_viewport.Right == limits[i].X - 1 && lib_console_win32_test_viewport.Bottom == limits[i].Y - 1);
    }

    /* Metadata success is not enough: hosts may silently retain a smaller
     * backing buffer. Restore the saved buffer before cursor/viewport. */
    lib_console_win32_test_buffer_size = (lib_win32_coord){20,10};
    lib_console_win32_test_viewport = (lib_win32_small_rect){0,0,19,9};
    lib_console_win32_test_viewport_limit = (lib_win32_coord){120,30};
    lib_console_win32_test_palette_resize_after_set=LIB_TRUE;
    lib_console_win32_test_palette_resize_size=(lib_win32_coord){120,29};
    lib_console_win32_test_resize_attempts=0u;
    lib_console_win32_test_native_cursor=(lib_win32_coord){0,0}; lib_console_win32_test_cursor_positions=0u;
    lib_test_assert(lib_console_win32_apply_display(output,&saved,LIB_TRUE)==LIB_STATUS_IO_ERROR);
    lib_test_assert(lib_console_win32_test_resize_attempts==0u && lib_console_win32_test_cursor_positions==0u);
    lib_console_win32_test_palette_resize_after_set=LIB_FALSE;

    lib_console_win32_test_buffer_size = (lib_win32_coord){20,10};
    lib_console_win32_test_viewport = (lib_win32_small_rect){0,0,19,9};
    lib_console_win32_test_viewport_limit = (lib_win32_coord){120,30};
    lib_console_win32_test_native_cursor=(lib_win32_coord){0,0}; lib_console_win32_test_cursor_positions=0u;
    lib_console_win32_test_cursor_ok=0;
    lib_test_assert(lib_console_win32_apply_display(output,&saved,LIB_TRUE)==LIB_STATUS_IO_ERROR);
    lib_test_assert(lib_console_win32_test_cursor_positions==1u && lib_console_win32_test_native_cursor.X==0 && lib_console_win32_test_native_cursor.Y==0);
    lib_test_assert(lib_console_win32_test_viewport.Right==19 && lib_console_win32_test_viewport.Bottom==9);
    lib_console_win32_test_cursor_ok=1;

    lib_console_win32_test_buffer_size = (lib_win32_coord){20,10};
    lib_console_win32_test_viewport = (lib_win32_small_rect){0,0,19,9};
    lib_console_win32_test_viewport_limit = (lib_win32_coord){120,30};
    lib_console_win32_test_fail_viewport_set = LIB_TRUE;
    lib_test_assert(lib_console_win32_apply_display(output,&saved,LIB_TRUE)==LIB_STATUS_IO_ERROR);
    lib_test_assert(lib_console_win32_test_buffer_size.X==120 && lib_console_win32_test_buffer_size.Y==60);
    lib_test_assert(lib_console_win32_test_viewport.Right==19 && lib_console_win32_test_viewport.Bottom==9);
    lib_console_win32_test_fail_viewport_set = LIB_FALSE;
    /* A successful viewport API may still resize the buffer. Reject a
     * truncated handoff; do not resize again and claim content survived. */
    lib_console_win32_test_viewport_resizes_buffer = LIB_TRUE;
    lib_console_win32_test_resize_attempts = 0u;
    lib_test_assert(lib_console_win32_apply_display(output,&saved,LIB_TRUE)==LIB_STATUS_IO_ERROR);
    lib_test_assert(lib_console_win32_test_buffer_size.X==120 && lib_console_win32_test_buffer_size.Y==30 && lib_console_win32_test_resize_attempts==0u);
    lib_console_win32_test_viewport_resizes_buffer = LIB_FALSE;
    lib_console_win32_test_limit_viewport = LIB_FALSE;
    lib_console_win32_test_buffer_size = (lib_win32_coord){80,30};
    lib_console_win32_test_viewport = (lib_win32_small_rect){0,0,79,29};
    lib_console_win32_test_palette_sets = 0u;
    lib_console_win32_test_palette_set_ok = 0;
}

static void lib_console_win32_test_check_cooked_input(lib_console_backend *b)
{
    lib_win32_wchar line[2200];
    /* A retained raw handle never turns a failed mode setup into success. */
    b->raw_output=(lib_win32_handle)1;
    lib_console_win32_test_mode_query_ok=LIB_FALSE;
    lib_test_assert(lib_console_win32_prepare_output(b,LIB_CONSOLE_RAW_EVENTS)==LIB_STATUS_IO_ERROR);
    lib_console_win32_test_mode_query_ok=LIB_TRUE; lib_console_win32_test_underline_mode_ok=LIB_FALSE;
    lib_test_assert(lib_console_win32_prepare_output(b,LIB_CONSOLE_RAW_EVENTS)==LIB_STATUS_IO_ERROR);
    lib_console_win32_test_underline_mode_ok=LIB_TRUE;
    lib_test_assert(lib_console_win32_prepare_output(b,LIB_CONSOLE_RAW_EVENTS)==LIB_STATUS_OK);
    lib_test_assert(lib_console_win32_test_output_flags & LIB_WIN32_ENABLE_LVB_GRID_WORLDWIDE);
    lib_test_assert(lib_console_create(&b->console)==LIB_STATUS_OK);
    lib_console_win32_test_underline_mode_ok=LIB_FALSE;
    lib_test_assert(lib_console_backend_activate(b,b->console,LIB_CONSOLE_RAW_EVENTS,1,1)==LIB_STATUS_IO_ERROR);
    lib_console_win32_test_underline_mode_ok=LIB_TRUE;
    b->raw_output=LIB_NULL;
    lib_console_set_event_sink(b->console,lib_console_win32_test_receive,LIB_NULL);
    lib_console_set_generation(b->console,1);
    b->generation=1; b->mode=LIB_CONSOLE_COOKED_LINES;
    lib_console_win32_test_stop=b->stop_event=lib_win32_create_event_a(LIB_NULL,LIB_WIN32_TRUE,LIB_WIN32_FALSE,LIB_NULL); lib_test_assert(lib_console_win32_test_stop);
    for (lib_u32 n=1022;n<=1024;++n) {
        for (lib_u32 i=0;i<n;++i) line[i]='x';
        lib_memory_copy(line+n,L"\r\nhelp\r\n",sizeof(L"\r\nhelp\r\n")); lib_console_win32_test_input=line;
        for (lib_console_win32_test_chunk=1;lib_console_win32_test_chunk<=1023;lib_console_win32_test_chunk+=1022) {
            lib_console_win32_test_input=line; lib_console_win32_test_delivered=0;
            lib_console_win32_reader(b);
            lib_test_assert(lib_console_win32_test_delivered==1);
            lib_test_assert(lib_console_win32_test_received.kind==(n>1023 ? LIB_CONSOLE_EVENT_REJECTED_LINE : LIB_CONSOLE_EVENT_COOKED_LINE));
            lib_test_assert(lib_console_win32_test_received.value.line.length==(n>1023 ? 0 : n));
            lib_console_win32_reader(b);
            lib_test_assert(lib_console_win32_test_delivered==2 && lib_console_win32_test_received.kind==LIB_CONSOLE_EVENT_COOKED_LINE);
            lib_test_assert(lib_text_compare(lib_console_win32_test_received.value.line.text,"help")==0);
        }
    }
    /* Native fragments may split a surrogate pair; capacity counts UTF-8 bytes. */
    for (lib_console_win32_test_chunk=1u;lib_console_win32_test_chunk<=4u;++lib_console_win32_test_chunk) {
        lib_console_win32_test_input=L"\u6d4b\U0001f3b5\r\n"; lib_console_win32_test_delivered=0;
        lib_console_win32_reader(b);
        lib_test_assert(lib_console_win32_test_delivered==1 && lib_console_win32_test_received.kind==LIB_CONSOLE_EVENT_COOKED_LINE);
        lib_test_assert(lib_console_win32_test_received.value.line.length==7u &&
            lib_text_compare(lib_console_win32_test_received.value.line.text,"\xe6\xb5\x8b\xf0\x9f\x8e\xb5")==0);
    }
    for (lib_u32 n=341u;n<=342u;++n) {
        for (lib_u32 i=0;i<n;++i) line[i]=0x6d4bu;
        lib_memory_copy(line+n,L"\r\nhelp\r\n",sizeof(L"\r\nhelp\r\n"));
        lib_console_win32_test_input=line; lib_console_win32_test_delivered=0; lib_console_win32_test_chunk=7u;
        lib_console_win32_reader(b);
        lib_test_assert(lib_console_win32_test_received.kind==(n==341u ? LIB_CONSOLE_EVENT_COOKED_LINE : LIB_CONSOLE_EVENT_REJECTED_LINE));
        lib_test_assert(lib_console_win32_test_received.value.line.length==(n==341u ? 1023u : 0u));
        lib_console_win32_reader(b);
        lib_test_assert(lib_console_win32_test_delivered==2 && lib_text_compare(lib_console_win32_test_received.value.line.text,"help")==0);
    }
    const lib_win32_wchar invalid[][5] = {
        {0xd800u,'\r','\n',0u}, {0xdc00u,'\r','\n',0u}, {0xd800u,'x','\r','\n',0u}};
    for (lib_size i=0u;i<3u;++i) {
        lib_console_win32_test_input=invalid[i]; lib_console_win32_test_delivered=0; lib_console_win32_test_chunk=1u;
        lib_console_win32_reader(b);
        lib_test_assert(lib_console_win32_test_delivered==1 && lib_console_win32_test_received.kind==LIB_CONSOLE_EVENT_REJECTED_LINE && !lib_console_win32_test_received.value.line.length);
    }
    lib_console_win32_test_input=L"\r\n"; lib_console_win32_reader(b);
    lib_test_assert(lib_console_win32_test_received.kind==LIB_CONSOLE_EVENT_COOKED_LINE && !lib_console_win32_test_received.value.line.length);
    for (lib_u32 i=0;i<2048u;++i) line[i]='x';
    lib_memory_copy(line+2048,L"\r\n",sizeof(L"\r\n"));lib_console_win32_test_input=line;
    lib_console_win32_test_reads=0;lib_console_win32_test_cancel_at=2;lib_console_win32_test_chunk=7;lib_console_win32_test_delivered=0;
    lib_console_win32_reader(b);lib_test_assert(lib_console_win32_test_delivered==0);lib_win32_reset_event(lib_console_win32_test_stop);lib_console_win32_test_cancel_at=0;
    lib_console_win32_test_input = LIB_NULL;
}

static void lib_console_win32_test_check_palette(lib_console_backend *b, lib_console_text_frame *f)
{
    f->columns=80;f->rows=25;f->cells[0].character=0x2588;f->palette[0]=1;
    f->cells_unchanged=LIB_TRUE; /* No prior native output still forces a write. */
    lib_test_assert(lib_console_backend_write_text_frame_bound(b,b->console,2,f)==LIB_STATUS_INVALID_STATE);
    for(lib_i32 i=0;i<2;++i) lib_test_assert(lib_console_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_OK);
    lib_test_assert(lib_console_win32_test_first_cell==0x2588 && lib_console_win32_test_writes==1 && lib_console_win32_test_palette_attempts==2);
    lib_test_assert(lib_console_win32_test_captured_region.Bottom==24);
    lib_console_win32_test_palette_query_ok=1;
    lib_test_assert(lib_console_backend_write_text_frame_bound(b,b->console,1,f)==0);
    lib_test_assert(b->previous_palette[0]==0 && lib_console_win32_test_palette_sets==1);
    lib_console_win32_test_palette_set_ok=1;
    lib_test_assert(lib_console_backend_write_text_frame_bound(b,b->console,1,f)==0);
    lib_test_assert(b->previous_palette[0]==1 && lib_console_win32_test_palette_sets==2);
    lib_test_assert(lib_console_win32_test_buffer_size.Y==30); /* Palette metadata precedes surface preparation. */
    lib_test_assert(lib_console_backend_write_text_frame_bound(b,b->console,1,f)==0);
    lib_test_assert(lib_console_win32_test_palette_sets==2);
    f->palette[0]=2;
    lib_console_win32_test_fail_viewport_set=LIB_TRUE;
    lib_test_assert(lib_console_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_IO_ERROR);
    lib_test_assert(b->previous_palette[0]==1);
    lib_console_win32_test_fail_viewport_set=LIB_FALSE;
    lib_test_assert(lib_console_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_OK);
    lib_test_assert(b->previous_palette[0]==2 && lib_console_win32_test_palette_sets==4);
    /* Palette changes invalidate old cells; the existing frame preparation
     * establishes capacity for the complete new frame. */
    lib_console_win32_test_palette_resize_after_set=LIB_TRUE;
    lib_console_win32_test_palette_resize_size=(lib_win32_coord){80,24};
    f->palette[0]=3;
    lib_u32 before_palette_resize=lib_console_win32_test_writes;
    lib_test_assert(lib_console_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_OK);
    lib_test_assert(lib_console_win32_test_buffer_size.X==80 && lib_console_win32_test_buffer_size.Y==25);
    lib_test_assert(lib_console_win32_test_writes==before_palette_resize+1u);
    lib_test_assert(lib_console_win32_test_captured_region.Bottom==24);
    lib_console_win32_test_palette_resize_after_set=LIB_FALSE;
}

static void lib_console_win32_test_check_cursor(lib_console_backend *b, lib_console_text_frame *f)
{
    /* Successful cell output followed by cursor failure is not a committed
     * frame. Reusing the preceding input must repaint, not retain failed B. */
    f->cells_unchanged=LIB_FALSE; f->cells[0].character='B'; lib_console_win32_test_cursor_ok=0;
    lib_test_assert(lib_console_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_IO_ERROR);
    lib_test_assert(!b->previous_columns && !b->previous_rows);
    lib_u32 before_cursor_retry=lib_console_win32_test_writes;
    f->cells_unchanged=LIB_TRUE; f->cells[0].character=0x2588; lib_console_win32_test_cursor_ok=1;
    lib_test_assert(lib_console_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_OK);
    lib_test_assert(lib_console_win32_test_writes==before_cursor_retry+1u && lib_console_win32_test_first_cell==0x2588);
    /* Native approximation consumes the already normalized scanline range. */
    f->font_height=16; f->cursor_top=14; f->cursor_bottom=15;
    f->cursor_visible=LIB_TRUE;
    lib_test_assert(lib_console_backend_write_text_frame_bound(b,b->console,1,f)==0);
    lib_test_assert(lib_console_win32_test_last_cursor.dwSize==12 && lib_console_win32_test_last_cursor.bVisible);
    lib_console_win32_test_cursor_positions=0u;
    lib_test_assert(lib_console_backend_write_text_frame_bound(b,b->console,1,f)==0);
    f->cells_unchanged=LIB_FALSE;
    f->cells[0].character='C';
    lib_test_assert(lib_console_backend_write_text_frame_bound(b,b->console,1,f)==0);
    lib_test_assert(lib_console_win32_test_cursor_positions==0u);
    f->cells_unchanged=LIB_TRUE;
    /* Host resize invalidates reused cells even with unchanged backing extent.
     * A stale writer must not consume the request, nor the next redraw repeat it. */
    lib_u32 before_resize = lib_console_win32_test_writes;
    lib_atomic_i32_store_explicit(&b->redraw_pending, 1, LIB_MEMORY_ORDER_RELAXED);
    lib_test_assert(lib_console_backend_write_text_frame_bound(b,b->console,2,f)==LIB_STATUS_INVALID_STATE);
    lib_test_assert(lib_console_backend_write_text_frame_bound(b,b->console,1,f)==0);
    lib_test_assert(lib_console_win32_test_writes==before_resize+1u && lib_console_win32_test_cursor_positions==0u);
    lib_test_assert(lib_console_backend_write_text_frame_bound(b,b->console,1,f)==0);
    lib_test_assert(lib_console_win32_test_writes==before_resize+1u && lib_console_win32_test_cursor_positions==0u);
    ++lib_console_win32_test_native_cursor.X;
    lib_test_assert(lib_console_backend_write_text_frame_bound(b,b->console,1,f)==0);
    lib_test_assert(lib_console_win32_test_cursor_positions==1u && lib_console_win32_test_native_cursor.X==f->cursor_column);
    f->cursor_visible=LIB_FALSE;
    lib_test_assert(lib_console_backend_write_text_frame_bound(b,b->console,1,f)==0);
    lib_test_assert(!lib_console_win32_test_last_cursor.bVisible);
    f->cursor_visible=LIB_TRUE; f->cursor_top=9; f->cursor_bottom=8;
    lib_test_assert(lib_console_backend_write_text_frame_bound(b,b->console,1,f)==0);
    lib_test_assert(lib_console_win32_test_last_cursor.dwSize==100 && lib_console_win32_test_last_cursor.bVisible && lib_console_win32_test_cursor_positions==1u);
    for (lib_i32 axis=0;axis<2;++axis) {
        lib_u32 before=lib_console_win32_test_writes;
        if (axis==0) lib_console_win32_test_buffer_size.Y=24;
        else lib_console_win32_test_buffer_size.X=40;
        lib_test_assert(lib_console_backend_write_text_frame_bound(b,b->console,1,f)==0);
        lib_test_assert(lib_console_win32_test_buffer_size.X>=80 && lib_console_win32_test_buffer_size.Y>=25 && lib_console_win32_test_writes==before+1);
        lib_test_assert(lib_console_backend_write_text_frame_bound(b,b->console,1,f)==0);
        lib_test_assert(lib_console_win32_test_writes==before+1);
    }
    lib_console_win32_test_cursor_ok=0;
    lib_test_assert(lib_console_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_IO_ERROR);
    f->cursor_visible=LIB_TRUE;
    lib_test_assert(lib_console_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_IO_ERROR);
    lib_console_win32_test_cursor_ok=1;
    lib_test_assert(lib_console_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_OK);
}

static void lib_console_win32_test_check_stream(lib_console_backend *b, lib_console_text_frame *f)
{
    lib_u32 previous_writes=lib_console_win32_test_writes;
    lib_test_assert(lib_console_backend_write_bound(b,b->console,2,"x",1)==LIB_STATUS_INVALID_STATE);
    lib_test_assert(b->previous_columns==80 && b->previous_rows==25);
    lib_test_assert(lib_console_backend_write_text_frame_bound(b,b->console,1,f)==0 && lib_console_win32_test_writes==previous_writes);
    for (lib_i32 scenario=0;scenario<3;++scenario) {
        lib_console_win32_test_text_result=scenario!=2; lib_console_win32_test_text_written=scenario==1 ? 0 : 1;
        lib_test_assert(lib_console_backend_write_bound(b,b->console,1,"x",1)==
            (scenario==0 ? LIB_STATUS_OK : LIB_STATUS_IO_ERROR));
        lib_test_assert(!b->previous_columns && !b->previous_rows);
        lib_test_assert(lib_console_backend_write_text_frame_bound(b,b->console,1,f)==0);
        lib_test_assert(lib_console_win32_test_writes==++previous_writes && b->previous_columns==80);
    }
    lib_console_win32_test_text_result=1; lib_console_win32_test_text_written=3; lib_console_win32_test_text_calls=0;
    lib_test_assert(lib_console_backend_write_bound(b,b->console,1,"\xe6\xb5\x8b\xf0\x9f\x8e\xb5",7)==LIB_STATUS_OK);
    lib_test_assert(lib_console_win32_test_text_calls==1 && lib_console_win32_test_text_units==3 && lib_console_win32_test_captured_text[0]==0x6d4b &&
        lib_console_win32_test_captured_text[1]==0xd83c && lib_console_win32_test_captured_text[2]==0xdfb5);
    lib_test_assert(lib_console_backend_write_bound(b,b->console,1,"\xf0\x9f",2)==LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(lib_console_backend_write_bound(b,b->console,2,"x",1)==LIB_STATUS_INVALID_STATE);
    lib_test_assert(lib_console_win32_test_text_calls==1);
    lib_console_win32_test_text_written=2;
    lib_test_assert(lib_console_backend_write_bound(b,b->console,1,"\xe6\xb5\x8b\xf0\x9f\x8e\xb5",7)==LIB_STATUS_IO_ERROR);
    lib_test_assert(lib_console_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_OK);
}

static void lib_console_win32_test_check_retry_and_attributes(lib_console_backend *b, lib_console_text_frame *f)
{
    /* Failed B can partly overwrite A: retrying A must not hit the old cache. */
    for (lib_i32 failure=1;failure<=5;++failure) {
        f->cells_unchanged=LIB_FALSE;
        lib_console_win32_test_partial_write=failure; f->cells[0].character='B';
        lib_test_assert(lib_console_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_IO_ERROR);
        lib_test_assert(!b->previous_columns && !b->previous_rows);
        lib_u32 attempted=lib_console_win32_test_writes;
        lib_console_win32_test_partial_write=0; f->cells[0].character=0x2588;
        lib_test_assert(lib_console_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_OK);
        lib_test_assert(lib_console_win32_test_writes==attempted+1 && b->previous_columns==80);
    }
    for (lib_u32 attribute=0;attribute<256;++attribute) {
        f->cells_unchanged=LIB_FALSE;
        f->cells[0].attribute=(lib_u8)attribute;
        lib_test_assert(lib_console_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_OK);
        lib_test_assert(lib_console_win32_test_first_attribute==attribute);
        f->cells[0].underline=1u;
        lib_test_assert(lib_console_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_OK);
        lib_test_assert(lib_console_win32_test_first_attribute==(attribute | LIB_WIN32_COMMON_LVB_UNDERSCORE));
        f->cells[0].underline=0u;
        lib_u32 completed=lib_console_win32_test_writes;
        f->cells_unchanged=LIB_TRUE;
        lib_test_assert(lib_console_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_OK);
        lib_test_assert(lib_console_win32_test_writes==completed);
    }
}

static void lib_console_win32_test_set_last_cell(lib_console_text_frame *frame, lib_u16 rows, lib_u16 marker)
{
    frame->rows = rows;
    lib_memory_set(frame->cells, 0, frame->capacity * sizeof(*frame->cells));
    frame->cells[(lib_size)rows * 80u - 1u].character = marker;
}

static void lib_console_win32_test_check_cleared_rows(lib_u32 first, lib_u32 end)
{
    for (lib_u32 cell = first * 80u; cell < end * 80u; ++cell)
        lib_test_assert(lib_console_win32_test_captured_cells[cell].Char.UnicodeChar == ' ');
}

static void lib_console_win32_test_check_output_extents(lib_console_backend *b, lib_console_text_frame *f)
{
    /* Taller modes reach the last cell; shrinking clears old lower rows
     * without tying raw output to the native viewport. */
    {
        const lib_u16 rows[] = {22u,25u,43u,50u,25u,50u};
        const lib_u16 write_rows[] = {25u,25u,43u,50u,50u,50u};
        for (lib_size i=0;i<sizeof(rows)/sizeof(rows[0]);++i) {
            lib_console_win32_test_set_last_cell(f, rows[i], 'Z');
            lib_test_assert(lib_console_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_OK);
            lib_test_assert(lib_console_win32_test_captured_cells[(lib_size)f->rows*80u-1u].Char.UnicodeChar=='Z');
            lib_test_assert(lib_console_win32_test_captured_region.Bottom==(lib_win32_short)(write_rows[i]-1u));
            lib_console_win32_test_check_cleared_rows(f->rows, write_rows[i]);
        }
    }
    /* A partial 50-to-25 clear invalidates the cached cells, but retrying
     * must still cover the former tail rather than leaving old characters. */
    f->cells_unchanged=LIB_FALSE;
    lib_console_win32_test_set_last_cell(f, 50u, 'T');
    lib_test_assert(lib_console_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_OK);
    lib_console_win32_test_set_last_cell(f, 25u, 'S');
    lib_console_win32_test_partial_write=2;
    lib_test_assert(lib_console_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_IO_ERROR);
    lib_test_assert(!b->previous_columns && !b->previous_rows && b->coverage_rows==50);
    lib_u32 attempted=lib_console_win32_test_writes;
    lib_console_win32_test_partial_write=0;
    lib_test_assert(lib_console_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_OK);
    lib_test_assert(lib_console_win32_test_writes==attempted+1 && lib_console_win32_test_captured_region.Bottom==49 && b->coverage_rows==25);
    lib_console_win32_test_check_cleared_rows(25u, 50u);
    /* An external backing-store shrink can happen even when 25 rows still
     * fit. Clamp the retained tail before choosing the native write extent. */
    lib_console_win32_test_set_last_cell(f, 50u, 'X');
    lib_test_assert(lib_console_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_OK);
    lib_console_win32_test_buffer_size=(lib_win32_coord){80,30};
    lib_console_win32_test_set_last_cell(f, 25u, 'Y');
    lib_test_assert(lib_console_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_OK);
    lib_test_assert(b->previous_columns==80 && b->previous_rows==25 && b->coverage_rows==25);
    lib_test_assert(lib_console_win32_test_captured_region.Bottom==29);
    lib_console_win32_test_buffer_size=(lib_win32_coord){120,60};
    /* A direct stream write invalidates copied cells but cannot discard the
     * tail that the following shorter frame must clear. */
    lib_console_win32_test_set_last_cell(f, 50u, 'V');
    lib_test_assert(lib_console_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_OK);
    lib_console_win32_test_text_result=1; lib_console_win32_test_text_written=1;
    lib_test_assert(lib_console_backend_write_bound(b,b->console,1,"x",1)==LIB_STATUS_OK);
    lib_test_assert(!b->previous_columns && !b->previous_rows && b->coverage_rows==50);
    lib_console_win32_test_set_last_cell(f, 25u, 'W');
    lib_test_assert(lib_console_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_OK);
    lib_test_assert(lib_console_win32_test_captured_region.Bottom==49 && b->coverage_rows==25);
    lib_console_win32_test_check_cleared_rows(25u, 50u);
    /* A smaller, scrolled viewport must not limit full-frame storage. */
    lib_console_win32_test_viewport=(lib_win32_small_rect){7,3,46,15};
    lib_console_win32_test_buffer_size=(lib_win32_coord){120,60};
    f->rows=50; f->cells[80u*50u-1u].character='Q';
    lib_test_assert(lib_console_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_OK);
    lib_test_assert(lib_console_win32_test_buffer_size.X==120 && lib_console_win32_test_buffer_size.Y==60);
    lib_test_assert(lib_console_win32_test_viewport.Left==7 && lib_console_win32_test_viewport.Top==3 && lib_console_win32_test_viewport.Right==46 && lib_console_win32_test_viewport.Bottom==15);
    lib_test_assert(lib_console_win32_test_captured_cells[80u*50u-1u].Char.UnicodeChar=='Q');
    /* Only backing-store failure or incomplete growth is an error. */
    lib_console_win32_test_buffer_size=(lib_win32_coord){40,13}; lib_console_win32_test_reject_resize=LIB_TRUE;
    lib_u32 completed=lib_console_win32_test_writes;
    lib_test_assert(lib_console_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_IO_ERROR);
    lib_test_assert(lib_console_win32_test_writes==completed);
    lib_console_win32_test_reject_resize=LIB_FALSE; lib_console_win32_test_ignore_resize=LIB_TRUE;
    lib_test_assert(lib_console_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_IO_ERROR);
    lib_test_assert(lib_console_win32_test_writes==completed);
    lib_console_win32_test_ignore_resize=LIB_FALSE;
    lib_test_assert(lib_console_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_OK);
    lib_test_assert(lib_console_win32_test_buffer_size.X==80 && lib_console_win32_test_buffer_size.Y==50);
    lib_test_assert(lib_console_win32_test_viewport.Left==7 && lib_console_win32_test_viewport.Top==3 && lib_console_win32_test_viewport.Right==46 && lib_console_win32_test_viewport.Bottom==15);
    /* Width changes use the same retained-extent contract as height changes.
     * Row padding is not visible, and a failed clear keeps the old width. */
    f->rows=25;
    lib_test_assert(lib_console_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_OK);
    f->columns=100; f->stride=104; f->cells[24u*104u+99u].character='Z';
    lib_test_assert(lib_console_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_OK);
    lib_test_assert(lib_console_win32_test_captured_region.Right==99 && lib_console_win32_test_captured_cells[2499].Char.UnicodeChar=='Z');
    f->columns=40; lib_console_win32_test_partial_write=2;
    lib_test_assert(lib_console_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_IO_ERROR);
    lib_test_assert(b->coverage_columns==100);
    lib_console_win32_test_partial_write=0;
    lib_test_assert(lib_console_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_OK);
    lib_test_assert(lib_console_win32_test_captured_region.Right==99 && b->coverage_columns==40);
    for (lib_u32 row=0;row<25;++row)
        for (lib_u32 col=40;col<100;++col)
            lib_test_assert(lib_console_win32_test_captured_cells[row*100u+col].Char.UnicodeChar==' ');
    f->columns=100;
    lib_test_assert(lib_console_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_OK);
    lib_console_win32_test_buffer_size.X=60; f->columns=40;
    lib_test_assert(lib_console_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_OK);
    lib_test_assert(lib_console_win32_test_captured_region.Right==59);
    f->columns=32768;
    lib_test_assert(lib_console_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_UNSUPPORTED);
}

int main(void)
{
    lib_console_backend b={0};
    lib_console_cell cells[80u * 50u] = {0};
    lib_console_text_frame f={.stride=80u, .capacity=80u*50u, .cells = cells};
    lib_console_win32_test_check_focus();
    lib_console_win32_test_standard_streams();
    lib_console_win32_test_check_cooked_input(&b);
    lib_test_assert(lib_base_sync_mutex_create(&b.output_lock)==LIB_STATUS_OK);
    b.output=(lib_win32_handle)1;
    lib_console_win32_test_check_display_restore(b.output);
    lib_console_win32_test_check_palette(&b, &f);
    lib_console_win32_test_check_cursor(&b, &f);
    lib_console_win32_test_check_stream(&b, &f);
    lib_console_win32_test_check_retry_and_attributes(&b, &f);
    lib_console_win32_test_check_output_extents(&b, &f);
    lib_base_sync_mutex_destroy(b.output_lock);lib_win32_close_handle(lib_console_win32_test_stop);lib_console_release(b.console);
    lib_console_win32_test_cooked_restore();
    /* Disposal must not restore native mode a second time. */
    lib_console_backend *disposed=lib_allocate_zero(1,sizeof(*disposed));
    disposed->input=disposed->output=disposed->cooked_output=LIB_WIN32_INVALID_HANDLE_VALUE;
    lib_test_assert(lib_base_sync_mutex_create(&disposed->output_lock)==LIB_STATUS_OK);
    lib_test_assert(lib_console_backend_deactivate(disposed,LIB_NULL)==LIB_STATUS_OK);
    lib_u32 restored=lib_console_win32_test_mode_sets;
    lib_console_backend_destroy(disposed);
    lib_test_assert(lib_console_win32_test_mode_sets==restored);
    /* A display restore failure must not close raw twice or skip cooked/input. */
    disposed=lib_allocate_zero(1,sizeof(*disposed));
    disposed->raw_output=disposed->output=(lib_win32_handle)(lib_uptr)1u;
    disposed->input=(lib_win32_handle)(lib_uptr)2u;
    disposed->cooked_output=(lib_win32_handle)(lib_uptr)3u;
    disposed->output_ready=LIB_TRUE;
    lib_console_win32_test_palette_query_ok=LIB_FALSE;
    lib_console_win32_test_failed_close=disposed->raw_output;
    lib_test_assert(lib_console_backend_destroy(disposed)==LIB_STATUS_IO_ERROR);
    lib_test_assert(lib_console_win32_test_close_count==3u && lib_console_win32_test_closed_handles[0]==(lib_win32_handle)(lib_uptr)1u &&
        lib_console_win32_test_closed_handles[1]==(lib_win32_handle)(lib_uptr)2u && lib_console_win32_test_closed_handles[2]==(lib_win32_handle)(lib_uptr)3u);
    lib_release(b.cells);
    return 0;
}
