#include "../retirement_interface.h"
#include "lib/types/test_interface.h"
#include "lib/types/os_scalar_interface.h"
#include "lib/types/os_window_interface.h"
#include "lib/types/os_sync_interface.h"

static lib_win32_handle waiting, proceed;
static lib_win32_hwnd created;
static lib_i32 scenario;
static lib_u32 foreground_requests, focus_requests;
static void (*input_scenario)(void *context);
static void paint_scenario(void);
static lib_u32 paint_ends;
static lib_i32 inject_output_failure;
static lib_u32 notification_attempts;
static lib_win32_bool LIB_WIN32_WINAPI startup_signal(lib_win32_handle h)
{ return scenario==19 ? LIB_WIN32_FALSE : lib_win32_set_event(h); }
static lib_win32_bool LIB_WIN32_WINAPI set_title(lib_win32_hwnd w, lib_win32_lpcwstr title)
{ return scenario==22 ? LIB_WIN32_FALSE : lib_win32_set_window_text_w(w,title); }
static lib_win32_uint_ptr LIB_WIN32_WINAPI start_timer(lib_win32_hwnd w,lib_win32_uint_ptr id,lib_win32_uint ms,lib_win32_timer_proc fn)
{ return scenario==15 || scenario==16 ? 0 : lib_win32_set_timer(w,id,ms,fn); }
static lib_win32_bool LIB_WIN32_WINAPI stop_timer(lib_win32_hwnd w,lib_win32_uint_ptr id)
{ return scenario==17 ? LIB_WIN32_FALSE : lib_win32_kill_timer(w,id); }
static lib_win32_bool LIB_WIN32_WINAPI notify(lib_win32_hwnd w, lib_win32_uint m, lib_win32_wparam a, lib_win32_lparam b)
{
    if(scenario==18) { ++notification_attempts; return LIB_WIN32_FALSE; }
    if (scenario == 14 && notification_attempts++ == 0) return LIB_WIN32_FALSE;
    return lib_win32_send_notify_message_w(w,m,a,b);
}
static lib_win32_bool LIB_WIN32_WINAPI invalidate(lib_win32_hwnd w,const lib_win32_rect *r,lib_win32_bool erase)
{ return inject_output_failure && scenario==9 ? LIB_WIN32_FALSE : lib_win32_invalidate_rect(w,r,erase); }
static lib_win32_bool LIB_WIN32_WINAPI blit(lib_win32_hdc d,lib_i32 x,lib_i32 y,lib_i32 w,lib_i32 h,lib_win32_hdc s,lib_i32 sx,lib_i32 sy,lib_i32 sw,lib_i32 sh,lib_win32_dword op)
{ return scenario==10 ? LIB_WIN32_FALSE : lib_win32_stretch_blt(d,x,y,w,h,s,sx,sy,sw,sh,op); }
static lib_win32_bool LIB_WIN32_WINAPI invert(lib_win32_hdc d,const lib_win32_rect *r)
{ return scenario==11 ? LIB_WIN32_FALSE : lib_win32_invert_rect(d,r); }
static lib_win32_hdc LIB_WIN32_WINAPI begin(lib_win32_hwnd w,lib_win32_paintstruct *p)
{ return inject_output_failure && scenario==12 ? LIB_NULL : lib_win32_begin_paint(w,p); }
static lib_win32_bool LIB_WIN32_WINAPI end(lib_win32_hwnd w,const lib_win32_paintstruct *p)
{ ++paint_ends; lib_win32_bool result=lib_win32_end_paint(w,p); return scenario==20 && inject_output_failure ? LIB_WIN32_FALSE : result; }
static lib_win32_bool LIB_WIN32_WINAPI dispose_cursor(lib_win32_hcursor cursor)
{ lib_win32_bool result=lib_win32_destroy_cursor(cursor); return scenario==21 ? LIB_WIN32_FALSE : result; }
static lib_win32_hcursor LIB_WIN32_WINAPI make_cursor(lib_win32_hinstance i,lib_i32 x,lib_i32 y,lib_i32 w,lib_i32 h,const void *a,const void *b)
{ return scenario==13 ? LIB_NULL : lib_win32_create_cursor(i,x,y,w,h,a,b); }
static lib_win32_hwnd LIB_WIN32_WINAPI create_window(lib_win32_dword ex, lib_win32_lpcwstr klass, lib_win32_lpcwstr title,
    lib_win32_dword style, lib_i32 x, lib_i32 y, lib_i32 width, lib_i32 height, lib_win32_hwnd parent, lib_win32_hmenu menu,
    lib_win32_hinstance instance, lib_win32_lpvoid param)
{
    created = lib_win32_create_window_ex_w(ex, klass, title, style, x, y, width, height,
        parent, menu, instance, param);
    lib_test_assert(created == LIB_NULL || lib_win32_is_window_unicode(created));
    return created;
}
static lib_win32_bool LIB_WIN32_WINAPI hide_window(lib_win32_hwnd window, lib_i32 command)
{ lib_test_assert(command == LIB_WIN32_SW_SHOWNA); return lib_win32_show_window(window, LIB_WIN32_SW_HIDE); }
static lib_win32_bool LIB_WIN32_WINAPI no_foreground(lib_win32_hwnd window)
{ lib_test_assert(window == created); ++foreground_requests; return LIB_WIN32_TRUE; }
static lib_win32_hwnd LIB_WIN32_WINAPI no_focus(lib_win32_hwnd window)
{ lib_test_assert(window == created); ++focus_requests; return window; }
static lib_win32_hdc LIB_WIN32_WINAPI create_dc(lib_win32_hdc dc)
{ return scenario == 2 ? LIB_NULL : lib_win32_create_compatible_dc(dc); }
static void dispatch_input(void);
static lib_win32_dword LIB_WIN32_WINAPI controlled_wait(lib_win32_dword count, const lib_win32_handle *handles,
    lib_win32_bool all, lib_win32_dword timeout, lib_win32_dword mask)
{
    (void)count; (void)handles; (void)all; (void)mask; (void)timeout;
    lib_win32_set_event(waiting);
    lib_test_assert(lib_win32_wait_for_single_object(proceed, LIB_WIN32_INFINITE) == LIB_WIN32_WAIT_OBJECT_0);
    inject_output_failure=1;
    if (scenario == 1 || scenario == 6) return LIB_WIN32_WAIT_FAILED;
    if (scenario == 3) lib_win32_post_quit_message(0);
    if (scenario == 4) lib_test_assert(lib_win32_destroy_window(created));
    if (scenario == 7 || scenario == 8) dispatch_input();
    if ((scenario >= 10 && scenario <= 12) || scenario==20) paint_scenario();
    lib_win32_send_message_w(created, LIB_WIN32_WM_APP + 1, 0, 0);
    /* Production waits on stop at index zero; report queued Window work. */
    return LIB_WIN32_WAIT_OBJECT_0 + 1u;
}
#undef lib_win32_create_window_ex_w
#undef lib_win32_show_window
#undef lib_win32_set_foreground_window
#undef lib_win32_set_focus
#undef lib_win32_create_compatible_dc
#define lib_win32_create_window_ex_w create_window
#define lib_win32_show_window hide_window
#define lib_win32_set_foreground_window no_foreground
#define lib_win32_set_focus no_focus
#define lib_win32_create_compatible_dc create_dc
#undef lib_win32_invalidate_rect
#undef lib_win32_stretch_blt
#undef lib_win32_invert_rect
#undef lib_win32_begin_paint
#undef lib_win32_end_paint
#undef lib_win32_create_cursor
#define lib_win32_invalidate_rect invalidate
#define lib_win32_stretch_blt blit
#define lib_win32_invert_rect invert
#define lib_win32_begin_paint begin
#define lib_win32_end_paint end
#define lib_win32_create_cursor make_cursor
#undef lib_win32_destroy_cursor
#define lib_win32_destroy_cursor dispose_cursor
#undef lib_win32_send_notify_message_w
#define lib_win32_send_notify_message_w notify
#undef lib_win32_set_timer
#undef lib_win32_kill_timer
#define lib_win32_set_timer start_timer
#define lib_win32_kill_timer stop_timer
#undef lib_win32_msg_wait_for_multiple_objects
#define lib_win32_msg_wait_for_multiple_objects controlled_wait
#undef lib_win32_set_event
#define lib_win32_set_event startup_signal
#undef lib_win32_set_window_text_w
#define lib_win32_set_window_text_w set_title
static lib_bool fail_raster;
static lib_win32_bool flush_masks(void)
{
    return lib_win32_gdi_flush() && !fail_raster;
}
#undef lib_win32_gdi_flush
#define lib_win32_gdi_flush flush_masks
#include "lib/window/win32/presentation.c"
#include "lib/window/win32/component.c"
static void paint_scenario(void)
{
    lib_window *ctx=win32_window_context(created);
    if (!ctx->surface.dc) return; /* First wake consumes the copied frame. */
    lib_win32_send_message_w(created,LIB_WIN32_WM_PAINT,0,0);
}


static void dispatch_input(void) { input_scenario(win32_window_context(created)->context); }
void lib_test_retirement_close(void)
{ lib_win32_send_message_a(created, LIB_WIN32_WM_CLOSE, 0, 0); }

lib_window *lib_test_retirement_raster(lib_bool fail)
{
    static lib_window context;
    fail_raster = fail;
    return &context;
}

void lib_test_retirement_dispose_raster(lib_window *window)
{ lib_test_assert(win32_window_destroy_surface(&window->masks) == LIB_STATUS_OK); }

void lib_test_retirement_setup(lib_i32 fault, void (*input)(void *))
{
    scenario = fault;
    input_scenario = input;
    foreground_requests = focus_requests = paint_ends = notification_attempts = 0u;
    inject_output_failure = 0;
    waiting = lib_win32_create_event_a(LIB_NULL, LIB_WIN32_TRUE, LIB_WIN32_FALSE, LIB_NULL);
    proceed = lib_win32_create_event_a(LIB_NULL, LIB_WIN32_TRUE, LIB_WIN32_FALSE, LIB_NULL);
    lib_test_assert(waiting && proceed);
}
lib_u32 lib_test_retirement_ready(void)
{
    lib_test_assert(lib_win32_wait_for_single_object(waiting, LIB_WIN32_INFINITE) == LIB_WIN32_WAIT_OBJECT_0);
    lib_test_assert(foreground_requests == focus_requests);
    return focus_requests;
}
void lib_test_retirement_proceed(void) { lib_win32_set_event(proceed); }
void lib_test_retirement_wait(lib_window *window)
{
    win32_window_state *state = (win32_window_state *)window;
    lib_test_assert(lib_win32_wait_for_single_object(state->worker, 5000u) == LIB_WIN32_WAIT_OBJECT_0);
    lib_test_assert(!lib_win32_is_window(created));
    if (scenario==10 || scenario==11) lib_test_assert(paint_ends>0);
}
void lib_test_retirement_dispose(void)
{
    lib_test_assert(!lib_win32_is_window(created));
    lib_win32_close_handle(waiting);
    lib_win32_close_handle(proceed);
}
