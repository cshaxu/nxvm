#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/atomic_interface.h"
#include "lib/types/test_interface.h"
#include "lib/types/os_scalar_interface.h"
#include "lib/types/os_file_interface.h"
#include "lib/types/os_console_interface.h"
#include "lib/types/os_sync_interface.h"
#include "lib/console/binding_interface.h"

static const lib_win32_wchar *input;
static lib_u32 chunk = 7, reads, cancel_at;
static lib_win32_handle stop;
static lib_win32_bool LIB_WIN32_WINAPI read_chunk(lib_win32_handle h, lib_win32_lpvoid bytes, lib_win32_dword capacity, lib_win32_lpdword count, lib_win32_lpvoid p)
{
    lib_u32 n = 0;
    (void)h; (void)p;
    while (input[n] && n < capacity && n < chunk) {
        ((lib_win32_wchar *)bytes)[n] = input[n];
        if (input[n++] == '\n') break;
    }
    input += n; *count = n;
    if (++reads == cancel_at) lib_win32_set_event(stop);
    return LIB_WIN32_TRUE;
}
static lib_u32 palette_attempts, palette_sets, writes;
static lib_i32 partial_write;
static lib_i32 text_result=1;
static lib_win32_dword text_written=1;
static lib_win32_wchar captured_text[32];
static lib_u32 text_calls, text_units;
static lib_win32_bool LIB_WIN32_WINAPI text_write(lib_win32_handle h,lib_win32_lpcvoid text,lib_win32_dword n,lib_win32_lpdword written,lib_win32_lpvoid r)
{
    (void)h;(void)r; ++text_calls; text_units=n;
    lib_test_assert(n<=32u);
    lib_memory_copy(captured_text,text,n*sizeof(*captured_text));
    *written=n==0 ? 0 : text_written;return text_result;
}
static lib_i32 palette_query_ok, palette_set_ok, cursor_ok = 1;
static lib_win32_wchar first_cell;
static lib_win32_word first_attribute;
static lib_win32_char_info captured_cells[80u * 50u];
static lib_win32_small_rect captured_region;
static lib_win32_coord buffer_size={80,30};
static lib_win32_small_rect viewport={0,0,79,29};
static lib_win32_coord native_cursor;
static lib_win32_coord viewport_limit;
static lib_bool limit_viewport, fail_viewport_set, viewport_resizes_buffer;
static lib_bool reject_resize, ignore_resize;
static lib_u32 resize_attempts;
static lib_win32_small_rect palette_metadata_window;
static lib_win32_coord palette_resize_size;
static lib_bool palette_metadata_received, palette_resize_after_set;
static lib_win32_bool LIB_WIN32_WINAPI screen_info(lib_win32_handle h, lib_win32_console_screen_buffer_info *p)
{
    (void)h;
    lib_memory_set(p, 0, sizeof(*p));
    p->dwSize=buffer_size;
    p->dwMaximumWindowSize=buffer_size;
    if (limit_viewport) {
        if (p->dwMaximumWindowSize.X>viewport_limit.X) p->dwMaximumWindowSize.X=viewport_limit.X;
        if (p->dwMaximumWindowSize.Y>viewport_limit.Y) p->dwMaximumWindowSize.Y=viewport_limit.Y;
    }
    p->srWindow=viewport;
    p->dwCursorPosition=native_cursor;
    return LIB_WIN32_TRUE;
}
static lib_win32_bool LIB_WIN32_WINAPI resize_buffer(lib_win32_handle h,lib_win32_coord size)
{ (void)h; ++resize_attempts; if(reject_resize) return LIB_WIN32_FALSE; if(!ignore_resize) buffer_size=size; return LIB_WIN32_TRUE; }
static lib_win32_bool LIB_WIN32_WINAPI palette_get(lib_win32_handle h, lib_win32_console_screen_buffer_infoex *p)
{ (void)h; ++palette_attempts; p->cbSize=sizeof(*p); p->dwSize=buffer_size; p->srWindow=viewport; return palette_query_ok; }
static lib_win32_bool LIB_WIN32_WINAPI palette_set(lib_win32_handle h, lib_win32_console_screen_buffer_infoex *p)
{
    (void)h;
    ++palette_sets;
    palette_metadata_window=p->srWindow;
    palette_metadata_received=LIB_TRUE;
    if (palette_set_ok)
        buffer_size=palette_resize_after_set ? palette_resize_size : p->dwSize;
    return palette_set_ok;
}
static lib_win32_bool LIB_WIN32_WINAPI viewport_set(lib_win32_handle h, lib_win32_bool absolute,
    const lib_win32_small_rect *next)
{
    (void)h; (void)absolute;
    if(fail_viewport_set) return LIB_WIN32_FALSE;
    viewport=*next;
    if (viewport_resizes_buffer)
        buffer_size=(lib_win32_coord){next->Right-next->Left+1,next->Bottom-next->Top+1};
    return LIB_WIN32_TRUE;
}
static lib_win32_bool LIB_WIN32_WINAPI write_cells(lib_win32_handle h, const lib_win32_char_info *p, lib_win32_coord a, lib_win32_coord b, lib_win32_small_rect *r)
{
    (void)h; (void)a; (void)b; ++writes; first_cell=p[0].Char.UnicodeChar;
    first_attribute=p[0].Attributes;
    captured_region=*r;
    lib_memory_copy(captured_cells,p,(lib_size)a.X*a.Y*sizeof(*p));
    if (r->Bottom>=buffer_size.Y) r->Bottom=buffer_size.Y-1;
    if (partial_write==1) r->Right=39;
    if (partial_write==2) r->Bottom=11;
    if (partial_write==3) r->Left=1;
    if (partial_write==4) r->Top=1;
    return partial_write!=5;
}
static lib_win32_console_cursor_info last_cursor;
static lib_win32_bool LIB_WIN32_WINAPI cursor_info(lib_win32_handle h, const lib_win32_console_cursor_info *p)
{ (void)h; last_cursor=*p; return cursor_ok; }
static lib_u32 cursor_positions;
static lib_win32_bool LIB_WIN32_WINAPI cursor_position(lib_win32_handle h, lib_win32_coord p)
{ (void)h; ++cursor_positions; if (cursor_ok) native_cursor=p; return cursor_ok; }
static lib_u32 readers_started, mode_sets;
static lib_win32_handle failed_close, closed_handles[4];
static lib_u32 close_count;
static lib_win32_bool LIB_WIN32_WINAPI close_handle(lib_win32_handle handle)
{
    if (failed_close != LIB_NULL) {
        lib_test_assert(close_count < 4u);
        closed_handles[close_count++] = handle;
        return handle != failed_close;
    }
    return lib_win32_close_handle(handle);
}
static lib_bool mode_query_ok=LIB_TRUE, underline_mode_ok=LIB_TRUE;
static lib_win32_dword output_flags;
static lib_win32_bool LIB_WIN32_WINAPI get_mode(lib_win32_handle h, lib_win32_lpdword mode)
{ (void)h; *mode=0u; return mode_query_ok; }
static lib_win32_bool LIB_WIN32_WINAPI set_mode(lib_win32_handle h, lib_win32_dword mode)
{ (void)h; ++mode_sets; output_flags=mode; return !(mode & LIB_WIN32_ENABLE_LVB_GRID_WORLDWIDE) || underline_mode_ok; }
static lib_win32_bool LIB_WIN32_WINAPI flush_input(lib_win32_handle h) { (void)h; return LIB_WIN32_TRUE; }
static lib_win32_handle LIB_WIN32_WINAPI start_reader(lib_win32_lpsecurity_attributes a, lib_win32_size_t size,
    lib_win32_thread_start_routine entry, lib_win32_lpvoid arg, lib_win32_dword flags, lib_win32_lpdword id)
{
    (void)a; (void)size; (void)entry; (void)arg; (void)flags; (void)id;
    ++readers_started;
    return lib_win32_create_event_a(LIB_NULL, LIB_WIN32_TRUE, LIB_WIN32_TRUE, LIB_NULL); /* deterministic joined worker */
}
#undef lib_win32_create_thread
#define lib_win32_create_thread start_reader
#undef lib_win32_set_console_mode
#define lib_win32_set_console_mode set_mode
#undef lib_win32_get_console_mode
#define lib_win32_get_console_mode get_mode
#undef lib_win32_flush_console_input_buffer
#define lib_win32_flush_console_input_buffer flush_input
#undef lib_win32_read_console_w
#define lib_win32_read_console_w read_chunk
#undef lib_win32_write_console_w
#define lib_win32_write_console_w text_write
#undef lib_win32_get_console_screen_buffer_info
#define lib_win32_get_console_screen_buffer_info screen_info
#undef lib_win32_set_console_screen_buffer_size
#define lib_win32_set_console_screen_buffer_size resize_buffer
#undef lib_win32_get_console_screen_buffer_info_ex
#define lib_win32_get_console_screen_buffer_info_ex palette_get
#undef lib_win32_set_console_screen_buffer_info_ex
#define lib_win32_set_console_screen_buffer_info_ex palette_set
#undef lib_win32_set_console_window_info
#define lib_win32_set_console_window_info viewport_set
#undef lib_win32_write_console_output_w
#define lib_win32_write_console_output_w write_cells
#undef lib_win32_set_console_cursor_info
#define lib_win32_set_console_cursor_info cursor_info
#undef lib_win32_set_console_cursor_position
#define lib_win32_set_console_cursor_position cursor_position
#undef lib_win32_close_handle
#define lib_win32_close_handle close_handle
#include "lib/console-broker/win32/reader.c"
#include "lib/console-broker/win32/output.c"
#include "lib/console-broker/win32/console.c"

static lib_u32 delivered;
static lib_console_event received;
static void receive(void *p, const lib_console_event *event)
{ (void)p; received=*event; ++delivered; }
static void cooked_restore(void)
{
    console_broker_backend b={0};
    lib_console *c;
    lib_bool pending = LIB_FALSE;
    lib_test_assert(lib_console_create(&c)==LIB_STATUS_OK);
    lib_console_set_generation(c,1);
    lib_console_set_event_sink(c,receive,LIB_NULL);
    b.keyboard.pending_high_surrogate=0xd83d;
    b.keyboard.pending_repeat_count=2;
    lib_test_assert(console_broker_backend_activate(&b,c,CONSOLE_BROKER_COOKED_LINES,1,0)==0);
    lib_test_assert(!b.keyboard.pending_high_surrogate && !b.keyboard.pending_repeat_count);
    lib_test_assert(!b.reader && !b.cooked_line_pending && readers_started==0);
    native_cursor=(lib_win32_coord){17,23}; cursor_positions=0u;
    lib_test_assert(console_broker_backend_request_cooked_line(&b)==0);
    lib_test_assert(b.reader && b.cooked_line_pending && readers_started==1 &&
        cursor_positions==0u && native_cursor.X==17 && native_cursor.Y==23);
    /* Cancellation preserves an unfinished request until join. */
    stop=b.stop_event; input=L"discarded\r\n"; reads=0; cancel_at=1;
    console_broker_reader(&b); cancel_at=0;
    lib_test_assert(b.cooked_line_pending);
    lib_test_assert(console_broker_backend_deactivate(&b,&pending)==0 && pending);
    lib_test_assert(!b.reader && !b.cooked_line_pending);
    lib_test_assert(console_broker_backend_activate(&b,c,CONSOLE_BROKER_COOKED_LINES,1,pending)==0);
    lib_test_assert(b.reader && b.cooked_line_pending && readers_started==2);
    input=L"complete\r\n";
    console_broker_reader(&b);
    lib_test_assert(!b.cooked_line_pending);
    lib_test_assert(console_broker_backend_deactivate(&b,&pending)==0 && !pending);
    lib_test_assert(console_broker_backend_activate(&b,c,CONSOLE_BROKER_COOKED_LINES,1,pending)==0);
    lib_test_assert(!b.reader && readers_started==2);
    lib_test_assert(console_broker_backend_deactivate(&b,&pending)==0 && !pending);
    lib_console_release(c);
}
static void check_display_restore(lib_win32_handle output)
{
    lib_win32_console_screen_buffer_infoex saved = { 0 };

    saved.cbSize = sizeof(saved);
    saved.dwSize = (lib_win32_coord){120,60};
    saved.srWindow = (lib_win32_small_rect){0,0,119,29};
    saved.dwCursorPosition = (lib_win32_coord){71,47};
    const lib_win32_coord limits[] = {{120,30}, {80,25}};
    limit_viewport = LIB_TRUE;
    palette_set_ok = 1;
    for (lib_size i = 0; i < sizeof(limits) / sizeof(limits[0]); ++i) {
        buffer_size = (lib_win32_coord){20,10};
        viewport = (lib_win32_small_rect){0,0,19,9};
        viewport_limit = limits[i];
        palette_metadata_received = LIB_FALSE;
        native_cursor = (lib_win32_coord){0,0};
        cursor_positions = 0u;
        lib_test_assert(console_broker_apply_display(output, &saved, LIB_TRUE) == LIB_STATUS_OK);
        lib_test_assert(palette_metadata_received);
        lib_test_assert(cursor_positions == 1u && native_cursor.X == 71 && native_cursor.Y == 47);
        lib_test_assert(palette_metadata_window.Left == 0 && palette_metadata_window.Top == 0 &&
            palette_metadata_window.Right == 20 && palette_metadata_window.Bottom == 10);
        lib_test_assert(buffer_size.X == 120 && buffer_size.Y == 60);
        lib_test_assert(viewport.Left == 0 && viewport.Top == 0 &&
            viewport.Right == limits[i].X - 1 && viewport.Bottom == limits[i].Y - 1);
    }

    /* Metadata success is not enough: hosts may silently retain a smaller
     * backing buffer. Restore the saved buffer before cursor/viewport. */
    buffer_size = (lib_win32_coord){20,10};
    viewport = (lib_win32_small_rect){0,0,19,9};
    viewport_limit = (lib_win32_coord){120,30};
    palette_resize_after_set=LIB_TRUE;
    palette_resize_size=(lib_win32_coord){120,29};
    resize_attempts=0u;
    native_cursor=(lib_win32_coord){0,0}; cursor_positions=0u;
    lib_test_assert(console_broker_apply_display(output,&saved,LIB_TRUE)==LIB_STATUS_IO_ERROR);
    lib_test_assert(resize_attempts==0u && cursor_positions==0u);
    palette_resize_after_set=LIB_FALSE;

    buffer_size = (lib_win32_coord){20,10};
    viewport = (lib_win32_small_rect){0,0,19,9};
    viewport_limit = (lib_win32_coord){120,30};
    native_cursor=(lib_win32_coord){0,0}; cursor_positions=0u;
    cursor_ok=0;
    lib_test_assert(console_broker_apply_display(output,&saved,LIB_TRUE)==LIB_STATUS_IO_ERROR);
    lib_test_assert(cursor_positions==1u && native_cursor.X==0 && native_cursor.Y==0);
    lib_test_assert(viewport.Right==19 && viewport.Bottom==9);
    cursor_ok=1;

    buffer_size = (lib_win32_coord){20,10};
    viewport = (lib_win32_small_rect){0,0,19,9};
    viewport_limit = (lib_win32_coord){120,30};
    fail_viewport_set = LIB_TRUE;
    lib_test_assert(console_broker_apply_display(output,&saved,LIB_TRUE)==LIB_STATUS_IO_ERROR);
    lib_test_assert(buffer_size.X==120 && buffer_size.Y==60);
    lib_test_assert(viewport.Right==19 && viewport.Bottom==9);
    fail_viewport_set = LIB_FALSE;
    /* A successful viewport API may still resize the buffer. Reject a
     * truncated handoff; do not resize again and claim content survived. */
    viewport_resizes_buffer = LIB_TRUE;
    resize_attempts = 0u;
    lib_test_assert(console_broker_apply_display(output,&saved,LIB_TRUE)==LIB_STATUS_IO_ERROR);
    lib_test_assert(buffer_size.X==120 && buffer_size.Y==30 && resize_attempts==0u);
    viewport_resizes_buffer = LIB_FALSE;
    limit_viewport = LIB_FALSE;
    buffer_size = (lib_win32_coord){80,30};
    viewport = (lib_win32_small_rect){0,0,79,29};
    palette_sets = 0u;
    palette_set_ok = 0;
}

static void check_cooked_input(console_broker_backend *b)
{
    lib_win32_wchar line[2200];
    /* A retained raw handle never turns a failed mode setup into success. */
    b->raw_output=(lib_win32_handle)1;
    mode_query_ok=LIB_FALSE;
    lib_test_assert(console_broker_prepare_output(b,CONSOLE_BROKER_RAW_EVENTS)==LIB_STATUS_IO_ERROR);
    mode_query_ok=LIB_TRUE; underline_mode_ok=LIB_FALSE;
    lib_test_assert(console_broker_prepare_output(b,CONSOLE_BROKER_RAW_EVENTS)==LIB_STATUS_IO_ERROR);
    underline_mode_ok=LIB_TRUE;
    lib_test_assert(console_broker_prepare_output(b,CONSOLE_BROKER_RAW_EVENTS)==LIB_STATUS_OK);
    lib_test_assert(output_flags & LIB_WIN32_ENABLE_LVB_GRID_WORLDWIDE);
    lib_test_assert(lib_console_create(&b->console)==LIB_STATUS_OK);
    underline_mode_ok=LIB_FALSE;
    lib_test_assert(console_broker_backend_activate(b,b->console,CONSOLE_BROKER_RAW_EVENTS,1,1)==LIB_STATUS_IO_ERROR);
    underline_mode_ok=LIB_TRUE;
    b->raw_output=LIB_NULL;
    lib_console_set_event_sink(b->console,receive,LIB_NULL);
    lib_console_set_generation(b->console,1);
    b->generation=1; b->mode=CONSOLE_BROKER_COOKED_LINES;
    stop=b->stop_event=lib_win32_create_event_a(LIB_NULL,LIB_WIN32_TRUE,LIB_WIN32_FALSE,LIB_NULL); lib_test_assert(stop);
    for (lib_u32 n=1022;n<=1024;++n) {
        for (lib_u32 i=0;i<n;++i) line[i]='x';
        lib_memory_copy(line+n,L"\r\nhelp\r\n",sizeof(L"\r\nhelp\r\n")); input=line;
        for (chunk=1;chunk<=1023;chunk+=1022) {
            input=line; delivered=0;
            console_broker_reader(b);
            lib_test_assert(delivered==1);
            lib_test_assert(received.kind==(n>1023 ? LIB_CONSOLE_EVENT_REJECTED_LINE : LIB_CONSOLE_EVENT_COOKED_LINE));
            lib_test_assert(received.value.line.length==(n>1023 ? 0 : n));
            console_broker_reader(b);
            lib_test_assert(delivered==2 && received.kind==LIB_CONSOLE_EVENT_COOKED_LINE);
            lib_test_assert(lib_text_compare(received.value.line.text,"help")==0);
        }
    }
    /* Native fragments may split a surrogate pair; capacity counts UTF-8 bytes. */
    for (chunk=1u;chunk<=4u;++chunk) {
        input=L"\u6d4b\U0001f3b5\r\n"; delivered=0;
        console_broker_reader(b);
        lib_test_assert(delivered==1 && received.kind==LIB_CONSOLE_EVENT_COOKED_LINE);
        lib_test_assert(received.value.line.length==7u &&
            lib_text_compare(received.value.line.text,"\xe6\xb5\x8b\xf0\x9f\x8e\xb5")==0);
    }
    for (lib_u32 n=341u;n<=342u;++n) {
        for (lib_u32 i=0;i<n;++i) line[i]=0x6d4bu;
        lib_memory_copy(line+n,L"\r\nhelp\r\n",sizeof(L"\r\nhelp\r\n"));
        input=line; delivered=0; chunk=7u;
        console_broker_reader(b);
        lib_test_assert(received.kind==(n==341u ? LIB_CONSOLE_EVENT_COOKED_LINE : LIB_CONSOLE_EVENT_REJECTED_LINE));
        lib_test_assert(received.value.line.length==(n==341u ? 1023u : 0u));
        console_broker_reader(b);
        lib_test_assert(delivered==2 && lib_text_compare(received.value.line.text,"help")==0);
    }
    const lib_win32_wchar invalid[][5] = {
        {0xd800u,'\r','\n',0u}, {0xdc00u,'\r','\n',0u}, {0xd800u,'x','\r','\n',0u}};
    for (lib_size i=0u;i<3u;++i) {
        input=invalid[i]; delivered=0; chunk=1u;
        console_broker_reader(b);
        lib_test_assert(delivered==1 && received.kind==LIB_CONSOLE_EVENT_REJECTED_LINE && !received.value.line.length);
    }
    input=L"\r\n"; console_broker_reader(b);
    lib_test_assert(received.kind==LIB_CONSOLE_EVENT_COOKED_LINE && !received.value.line.length);
    for (lib_u32 i=0;i<2048u;++i) line[i]='x';
    lib_memory_copy(line+2048,L"\r\n",sizeof(L"\r\n"));input=line;
    reads=0;cancel_at=2;chunk=7;delivered=0;
    console_broker_reader(b);lib_test_assert(delivered==0);lib_win32_reset_event(stop);cancel_at=0;
    input = LIB_NULL;
}

static void check_palette(console_broker_backend *b, lib_console_text_frame *f)
{
    f->columns=80;f->rows=25;f->cells[0].character=0x2588;f->palette[0]=1;
    f->cells_unchanged=LIB_TRUE; /* No prior native output still forces a write. */
    lib_test_assert(console_broker_backend_write_text_frame_bound(b,b->console,2,f)==LIB_STATUS_INVALID_STATE);
    for(lib_i32 i=0;i<2;++i) lib_test_assert(console_broker_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_OK);
    lib_test_assert(first_cell==0x2588 && writes==1 && palette_attempts==2);
    lib_test_assert(captured_region.Bottom==24);
    palette_query_ok=1;
    lib_test_assert(console_broker_backend_write_text_frame_bound(b,b->console,1,f)==0);
    lib_test_assert(b->previous_palette[0]==0 && palette_sets==1);
    palette_set_ok=1;
    lib_test_assert(console_broker_backend_write_text_frame_bound(b,b->console,1,f)==0);
    lib_test_assert(b->previous_palette[0]==1 && palette_sets==2);
    lib_test_assert(buffer_size.Y==30); /* Palette metadata precedes surface preparation. */
    lib_test_assert(console_broker_backend_write_text_frame_bound(b,b->console,1,f)==0);
    lib_test_assert(palette_sets==2);
    f->palette[0]=2;
    fail_viewport_set=LIB_TRUE;
    lib_test_assert(console_broker_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_IO_ERROR);
    lib_test_assert(b->previous_palette[0]==1);
    fail_viewport_set=LIB_FALSE;
    lib_test_assert(console_broker_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_OK);
    lib_test_assert(b->previous_palette[0]==2 && palette_sets==4);
    /* Palette changes invalidate old cells; the existing frame preparation
     * establishes capacity for the complete new frame. */
    palette_resize_after_set=LIB_TRUE;
    palette_resize_size=(lib_win32_coord){80,24};
    f->palette[0]=3;
    lib_u32 before_palette_resize=writes;
    lib_test_assert(console_broker_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_OK);
    lib_test_assert(buffer_size.X==80 && buffer_size.Y==25);
    lib_test_assert(writes==before_palette_resize+1u);
    lib_test_assert(captured_region.Bottom==24);
    palette_resize_after_set=LIB_FALSE;
}

static void check_cursor(console_broker_backend *b, lib_console_text_frame *f)
{
    /* Successful cell output followed by cursor failure is not a committed
     * frame. Reusing the preceding input must repaint, not retain failed B. */
    f->cells_unchanged=LIB_FALSE; f->cells[0].character='B'; cursor_ok=0;
    lib_test_assert(console_broker_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_IO_ERROR);
    lib_test_assert(!b->previous_columns && !b->previous_rows);
    lib_u32 before_cursor_retry=writes;
    f->cells_unchanged=LIB_TRUE; f->cells[0].character=0x2588; cursor_ok=1;
    lib_test_assert(console_broker_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_OK);
    lib_test_assert(writes==before_cursor_retry+1u && first_cell==0x2588);
    /* Native approximation consumes the already normalized scanline range. */
    f->font_height=16; f->cursor_top=14; f->cursor_bottom=15;
    f->cursor_visible=f->cursor_phase=LIB_TRUE;
    lib_test_assert(console_broker_backend_write_text_frame_bound(b,b->console,1,f)==0);
    lib_test_assert(last_cursor.dwSize==12 && last_cursor.bVisible);
    cursor_positions=0u;
    lib_test_assert(console_broker_backend_write_text_frame_bound(b,b->console,1,f)==0);
    f->cells_unchanged=LIB_FALSE;
    f->cells[0].character='C';
    lib_test_assert(console_broker_backend_write_text_frame_bound(b,b->console,1,f)==0);
    lib_test_assert(cursor_positions==0u);
    f->cells_unchanged=LIB_TRUE;
    /* Host resize invalidates reused cells even with unchanged backing extent.
     * A stale writer must not consume the request, nor the next redraw repeat it. */
    lib_u32 before_resize = writes;
    lib_atomic_i32_store_explicit(&b->redraw_pending, 1, LIB_MEMORY_ORDER_RELAXED);
    lib_test_assert(console_broker_backend_write_text_frame_bound(b,b->console,2,f)==LIB_STATUS_INVALID_STATE);
    lib_test_assert(console_broker_backend_write_text_frame_bound(b,b->console,1,f)==0);
    lib_test_assert(writes==before_resize+1u && cursor_positions==0u);
    lib_test_assert(console_broker_backend_write_text_frame_bound(b,b->console,1,f)==0);
    lib_test_assert(writes==before_resize+1u && cursor_positions==0u);
    ++native_cursor.X;
    lib_test_assert(console_broker_backend_write_text_frame_bound(b,b->console,1,f)==0);
    lib_test_assert(cursor_positions==1u && native_cursor.X==f->cursor_column);
    f->cursor_visible=LIB_FALSE;
    lib_test_assert(console_broker_backend_write_text_frame_bound(b,b->console,1,f)==0);
    lib_test_assert(!last_cursor.bVisible);
    f->cursor_visible=LIB_TRUE; f->cursor_top=9; f->cursor_bottom=8;
    lib_test_assert(console_broker_backend_write_text_frame_bound(b,b->console,1,f)==0);
    lib_test_assert(last_cursor.dwSize==100 && last_cursor.bVisible && cursor_positions==1u);
    for (lib_i32 axis=0;axis<2;++axis) {
        lib_u32 before=writes;
        if (axis==0) buffer_size.Y=24;
        else buffer_size.X=40;
        lib_test_assert(console_broker_backend_write_text_frame_bound(b,b->console,1,f)==0);
        lib_test_assert(buffer_size.X>=80 && buffer_size.Y>=25 && writes==before+1);
        lib_test_assert(console_broker_backend_write_text_frame_bound(b,b->console,1,f)==0);
        lib_test_assert(writes==before+1);
    }
    cursor_ok=0;
    lib_test_assert(console_broker_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_IO_ERROR);
    f->cursor_visible=f->cursor_phase=LIB_TRUE;
    lib_test_assert(console_broker_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_IO_ERROR);
    cursor_ok=1;
    lib_test_assert(console_broker_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_OK);
}

static void check_stream(console_broker_backend *b, lib_console_text_frame *f)
{
    lib_u32 previous_writes=writes;
    lib_test_assert(console_broker_backend_write_bound(b,b->console,2,"x",1)==LIB_STATUS_OK);
    lib_test_assert(b->previous_columns==80 && b->previous_rows==25);
    lib_test_assert(console_broker_backend_write_text_frame_bound(b,b->console,1,f)==0 && writes==previous_writes);
    for (lib_i32 scenario=0;scenario<3;++scenario) {
        text_result=scenario!=2; text_written=scenario==1 ? 0 : 1;
        lib_test_assert(console_broker_backend_write_bound(b,b->console,1,"x",1)==
            (scenario==0 ? LIB_STATUS_OK : LIB_STATUS_IO_ERROR));
        lib_test_assert(!b->previous_columns && !b->previous_rows);
        lib_test_assert(console_broker_backend_write_text_frame_bound(b,b->console,1,f)==0);
        lib_test_assert(writes==++previous_writes && b->previous_columns==80);
    }
    text_result=1; text_written=3; text_calls=0;
    lib_test_assert(console_broker_backend_write_bound(b,b->console,1,"\xe6\xb5\x8b\xf0\x9f\x8e\xb5",7)==LIB_STATUS_OK);
    lib_test_assert(text_calls==1 && text_units==3 && captured_text[0]==0x6d4b &&
        captured_text[1]==0xd83c && captured_text[2]==0xdfb5);
    lib_test_assert(console_broker_backend_write_bound(b,b->console,1,"\xf0\x9f",2)==LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(console_broker_backend_write_bound(b,b->console,2,"x",1)==LIB_STATUS_OK);
    lib_test_assert(text_calls==1);
    text_written=2;
    lib_test_assert(console_broker_backend_write_bound(b,b->console,1,"\xe6\xb5\x8b\xf0\x9f\x8e\xb5",7)==LIB_STATUS_IO_ERROR);
    lib_test_assert(console_broker_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_OK);
}

static void check_retry_and_attributes(console_broker_backend *b, lib_console_text_frame *f)
{
    /* Failed B can partly overwrite A: retrying A must not hit the old cache. */
    for (lib_i32 failure=1;failure<=5;++failure) {
        f->cells_unchanged=LIB_FALSE;
        partial_write=failure; f->cells[0].character='B';
        lib_test_assert(console_broker_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_IO_ERROR);
        lib_test_assert(!b->previous_columns && !b->previous_rows);
        lib_u32 attempted=writes;
        partial_write=0; f->cells[0].character=0x2588;
        lib_test_assert(console_broker_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_OK);
        lib_test_assert(writes==attempted+1 && b->previous_columns==80);
    }
    for (lib_u32 attribute=0;attribute<256;++attribute) {
        f->cells_unchanged=LIB_FALSE;
        f->cells[0].attribute=(lib_u8)attribute;
        lib_test_assert(console_broker_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_OK);
        lib_test_assert(first_attribute==attribute);
        f->cells[0].underline=1u;
        lib_test_assert(console_broker_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_OK);
        lib_test_assert(first_attribute==(attribute | LIB_WIN32_COMMON_LVB_UNDERSCORE));
        f->cells[0].underline=0u;
        lib_u32 completed=writes;
        f->cells_unchanged=LIB_TRUE;
        lib_test_assert(console_broker_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_OK);
        lib_test_assert(writes==completed);
    }
}

static void set_last_cell(lib_console_text_frame *frame, lib_u16 rows, lib_u16 marker)
{
    frame->rows = rows;
    lib_memory_set(frame->cells, 0, frame->capacity * sizeof(*frame->cells));
    frame->cells[(lib_size)rows * 80u - 1u].character = marker;
}

static void check_cleared_rows(lib_u32 first, lib_u32 end)
{
    for (lib_u32 cell = first * 80u; cell < end * 80u; ++cell)
        lib_test_assert(captured_cells[cell].Char.UnicodeChar == ' ');
}

static void check_output_extents(console_broker_backend *b, lib_console_text_frame *f)
{
    /* Taller modes reach the last cell; shrinking clears old lower rows
     * without tying raw output to the native viewport. */
    {
        const lib_u16 rows[] = {22u,25u,43u,50u,25u,50u};
        const lib_u16 write_rows[] = {25u,25u,43u,50u,50u,50u};
        for (lib_size i=0;i<sizeof(rows)/sizeof(rows[0]);++i) {
            set_last_cell(f, rows[i], 'Z');
            lib_test_assert(console_broker_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_OK);
            lib_test_assert(captured_cells[(lib_size)f->rows*80u-1u].Char.UnicodeChar=='Z');
            lib_test_assert(captured_region.Bottom==(lib_win32_short)(write_rows[i]-1u));
            check_cleared_rows(f->rows, write_rows[i]);
        }
    }
    /* A partial 50-to-25 clear invalidates the cached cells, but retrying
     * must still cover the former tail rather than leaving old characters. */
    f->cells_unchanged=LIB_FALSE;
    set_last_cell(f, 50u, 'T');
    lib_test_assert(console_broker_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_OK);
    set_last_cell(f, 25u, 'S');
    partial_write=2;
    lib_test_assert(console_broker_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_IO_ERROR);
    lib_test_assert(!b->previous_columns && !b->previous_rows && b->coverage_rows==50);
    lib_u32 attempted=writes;
    partial_write=0;
    lib_test_assert(console_broker_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_OK);
    lib_test_assert(writes==attempted+1 && captured_region.Bottom==49 && b->coverage_rows==25);
    check_cleared_rows(25u, 50u);
    /* An external backing-store shrink can happen even when 25 rows still
     * fit. Clamp the retained tail before choosing the native write extent. */
    set_last_cell(f, 50u, 'X');
    lib_test_assert(console_broker_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_OK);
    buffer_size=(lib_win32_coord){80,30};
    set_last_cell(f, 25u, 'Y');
    lib_test_assert(console_broker_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_OK);
    lib_test_assert(b->previous_columns==80 && b->previous_rows==25 && b->coverage_rows==25);
    lib_test_assert(captured_region.Bottom==29);
    buffer_size=(lib_win32_coord){120,60};
    /* A direct stream write invalidates copied cells but cannot discard the
     * tail that the following shorter frame must clear. */
    set_last_cell(f, 50u, 'V');
    lib_test_assert(console_broker_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_OK);
    text_result=1; text_written=1;
    lib_test_assert(console_broker_backend_write_bound(b,b->console,1,"x",1)==LIB_STATUS_OK);
    lib_test_assert(!b->previous_columns && !b->previous_rows && b->coverage_rows==50);
    set_last_cell(f, 25u, 'W');
    lib_test_assert(console_broker_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_OK);
    lib_test_assert(captured_region.Bottom==49 && b->coverage_rows==25);
    check_cleared_rows(25u, 50u);
    /* A smaller, scrolled viewport must not limit full-frame storage. */
    viewport=(lib_win32_small_rect){7,3,46,15};
    buffer_size=(lib_win32_coord){120,60};
    f->rows=50; f->cells[80u*50u-1u].character='Q';
    lib_test_assert(console_broker_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_OK);
    lib_test_assert(buffer_size.X==120 && buffer_size.Y==60);
    lib_test_assert(viewport.Left==7 && viewport.Top==3 && viewport.Right==46 && viewport.Bottom==15);
    lib_test_assert(captured_cells[80u*50u-1u].Char.UnicodeChar=='Q');
    /* Only backing-store failure or incomplete growth is an error. */
    buffer_size=(lib_win32_coord){40,13}; reject_resize=LIB_TRUE;
    lib_u32 completed=writes;
    lib_test_assert(console_broker_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_IO_ERROR);
    lib_test_assert(writes==completed);
    reject_resize=LIB_FALSE; ignore_resize=LIB_TRUE;
    lib_test_assert(console_broker_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_IO_ERROR);
    lib_test_assert(writes==completed);
    ignore_resize=LIB_FALSE;
    lib_test_assert(console_broker_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_OK);
    lib_test_assert(buffer_size.X==80 && buffer_size.Y==50);
    lib_test_assert(viewport.Left==7 && viewport.Top==3 && viewport.Right==46 && viewport.Bottom==15);
    /* Width changes use the same retained-extent contract as height changes.
     * Row padding is not visible, and a failed clear keeps the old width. */
    f->rows=25;
    lib_test_assert(console_broker_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_OK);
    f->columns=100; f->stride=104; f->cells[24u*104u+99u].character='Z';
    lib_test_assert(console_broker_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_OK);
    lib_test_assert(captured_region.Right==99 && captured_cells[2499].Char.UnicodeChar=='Z');
    f->columns=40; partial_write=2;
    lib_test_assert(console_broker_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_IO_ERROR);
    lib_test_assert(b->coverage_columns==100);
    partial_write=0;
    lib_test_assert(console_broker_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_OK);
    lib_test_assert(captured_region.Right==99 && b->coverage_columns==40);
    for (lib_u32 row=0;row<25;++row)
        for (lib_u32 col=40;col<100;++col)
            lib_test_assert(captured_cells[row*100u+col].Char.UnicodeChar==' ');
    f->columns=100;
    lib_test_assert(console_broker_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_OK);
    buffer_size.X=60; f->columns=40;
    lib_test_assert(console_broker_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_OK);
    lib_test_assert(captured_region.Right==59);
    f->columns=32768;
    lib_test_assert(console_broker_backend_write_text_frame_bound(b,b->console,1,f)==LIB_STATUS_UNSUPPORTED);
}

int main(void)
{
    console_broker_backend b={0};
    lib_console_cell cells[80u * 50u] = {0};
    lib_console_text_frame f={.stride=80u, .capacity=80u*50u, .cells = cells};
    check_cooked_input(&b);
    lib_test_assert(base_sync_mutex_create(&b.output_lock)==LIB_STATUS_OK);
    b.output=(lib_win32_handle)1;
    check_display_restore(b.output);
    check_palette(&b, &f);
    check_cursor(&b, &f);
    check_stream(&b, &f);
    check_retry_and_attributes(&b, &f);
    check_output_extents(&b, &f);
    base_sync_mutex_destroy(b.output_lock);lib_win32_close_handle(stop);lib_console_release(b.console);
    cooked_restore();
    /* Disposal must not restore native mode a second time. */
    console_broker_backend *disposed=lib_allocate_zero(1,sizeof(*disposed));
    disposed->input=disposed->output=disposed->cooked_output=LIB_WIN32_INVALID_HANDLE_VALUE;
    lib_test_assert(base_sync_mutex_create(&disposed->output_lock)==LIB_STATUS_OK);
    lib_test_assert(console_broker_backend_deactivate(disposed,LIB_NULL)==LIB_STATUS_OK);
    lib_u32 restored=mode_sets;
    console_broker_backend_destroy(disposed);
    lib_test_assert(mode_sets==restored);
    /* A display restore failure must not close raw twice or skip cooked/input. */
    disposed=lib_allocate_zero(1,sizeof(*disposed));
    disposed->raw_output=disposed->output=(lib_win32_handle)(lib_uptr)1u;
    disposed->input=(lib_win32_handle)(lib_uptr)2u;
    disposed->cooked_output=(lib_win32_handle)(lib_uptr)3u;
    disposed->output_ready=LIB_TRUE;
    palette_query_ok=LIB_FALSE;
    failed_close=disposed->raw_output;
    lib_test_assert(console_broker_backend_destroy(disposed)==LIB_STATUS_IO_ERROR);
    lib_test_assert(close_count==3u && closed_handles[0]==(lib_win32_handle)(lib_uptr)1u &&
        closed_handles[1]==(lib_win32_handle)(lib_uptr)2u && closed_handles[2]==(lib_win32_handle)(lib_uptr)3u);
    lib_release(b.cells);
    return 0;
}
