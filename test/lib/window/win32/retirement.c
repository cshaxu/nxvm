#include "../retirement_interface.h"
#include "lib/types/test_interface.h"
#include "lib/types/os_scalar_interface.h"
#include "lib/types/os_window_interface.h"
#include "lib/types/os_sync_interface.h"

static lib_win32_handle lib_window_win32_test_waiting, lib_window_win32_test_proceed;
static lib_win32_hwnd lib_window_win32_test_created;
static lib_i32 lib_window_win32_test_scenario;
static lib_u32 lib_window_win32_test_foreground_requests, lib_window_win32_test_focus_requests;
static void (*lib_window_win32_test_input_scenario)(void *context);
static void lib_window_win32_test_paint_scenario(void);
static lib_u32 lib_window_win32_test_paint_ends;
static lib_i32 lib_window_win32_test_inject_output_failure;
static lib_u32 lib_window_win32_test_notification_attempts;
static lib_win32_bool LIB_WIN32_WINAPI lib_window_win32_test_startup_signal(lib_win32_handle h)
{ return lib_window_win32_test_scenario==19 ? LIB_WIN32_FALSE : lib_win32_set_event(h); }
static lib_win32_bool LIB_WIN32_WINAPI lib_window_win32_test_set_title(lib_win32_hwnd w, lib_win32_lpcwstr title)
{ return lib_window_win32_test_scenario==22 ? LIB_WIN32_FALSE : lib_win32_set_window_text_w(w,title); }
static lib_win32_uint_ptr LIB_WIN32_WINAPI lib_window_win32_test_start_timer(lib_win32_hwnd w,lib_win32_uint_ptr id,lib_win32_uint ms,lib_win32_timer_proc fn)
{ return lib_window_win32_test_scenario==15 || lib_window_win32_test_scenario==16 ? 0 : lib_win32_set_timer(w,id,ms,fn); }
static lib_win32_bool LIB_WIN32_WINAPI lib_window_win32_test_stop_timer(lib_win32_hwnd w,lib_win32_uint_ptr id)
{ return lib_window_win32_test_scenario==17 ? LIB_WIN32_FALSE : lib_win32_kill_timer(w,id); }
static lib_win32_bool LIB_WIN32_WINAPI lib_window_win32_test_notify(lib_win32_hwnd w, lib_win32_uint m, lib_win32_wparam a, lib_win32_lparam b)
{
    if(lib_window_win32_test_scenario==18) { ++lib_window_win32_test_notification_attempts; return LIB_WIN32_FALSE; }
    if (lib_window_win32_test_scenario == 14 && lib_window_win32_test_notification_attempts++ == 0) return LIB_WIN32_FALSE;
    return lib_win32_send_notify_message_w(w,m,a,b);
}
static lib_win32_bool LIB_WIN32_WINAPI lib_window_win32_test_invalidate(lib_win32_hwnd w,const lib_win32_rect *r,lib_win32_bool erase)
{ return lib_window_win32_test_inject_output_failure && lib_window_win32_test_scenario==9 ? LIB_WIN32_FALSE : lib_win32_invalidate_rect(w,r,erase); }
static lib_win32_bool LIB_WIN32_WINAPI lib_window_win32_test_blit(lib_win32_hdc d,lib_i32 x,lib_i32 y,lib_i32 w,lib_i32 h,lib_win32_hdc s,lib_i32 sx,lib_i32 sy,lib_i32 sw,lib_i32 sh,lib_win32_dword op)
{ return lib_window_win32_test_scenario==10 ? LIB_WIN32_FALSE : lib_win32_stretch_blt(d,x,y,w,h,s,sx,sy,sw,sh,op); }
static lib_win32_bool LIB_WIN32_WINAPI lib_window_win32_test_invert(lib_win32_hdc d,const lib_win32_rect *r)
{ return lib_window_win32_test_scenario==11 ? LIB_WIN32_FALSE : lib_win32_invert_rect(d,r); }
static lib_win32_hdc LIB_WIN32_WINAPI lib_window_win32_test_begin(lib_win32_hwnd w,lib_win32_paintstruct *p)
{ return lib_window_win32_test_inject_output_failure && lib_window_win32_test_scenario==12 ? LIB_NULL : lib_win32_begin_paint(w,p); }
static lib_win32_bool LIB_WIN32_WINAPI lib_window_win32_test_end(lib_win32_hwnd w,const lib_win32_paintstruct *p)
{ ++lib_window_win32_test_paint_ends; lib_win32_bool result=lib_win32_end_paint(w,p); return lib_window_win32_test_scenario==20 && lib_window_win32_test_inject_output_failure ? LIB_WIN32_FALSE : result; }
static lib_win32_bool LIB_WIN32_WINAPI lib_window_win32_test_dispose_cursor(lib_win32_hcursor cursor)
{ lib_win32_bool result=lib_win32_destroy_cursor(cursor); return lib_window_win32_test_scenario==21 ? LIB_WIN32_FALSE : result; }
static lib_win32_hcursor LIB_WIN32_WINAPI lib_window_win32_test_make_cursor(lib_win32_hinstance i,lib_i32 x,lib_i32 y,lib_i32 w,lib_i32 h,const void *a,const void *b)
{ return lib_window_win32_test_scenario==13 ? LIB_NULL : lib_win32_create_cursor(i,x,y,w,h,a,b); }
static lib_win32_hwnd LIB_WIN32_WINAPI lib_window_win32_test_create_window(lib_win32_dword ex, lib_win32_lpcwstr klass, lib_win32_lpcwstr title,
    lib_win32_dword style, lib_i32 x, lib_i32 y, lib_i32 width, lib_i32 height, lib_win32_hwnd parent, lib_win32_hmenu menu,
    lib_win32_hinstance instance, lib_win32_lpvoid param)
{
    lib_window_win32_test_created = lib_win32_create_window_ex_w(ex, klass, title, style, x, y, width, height,
        parent, menu, instance, param);
    lib_test_assert(lib_window_win32_test_created == LIB_NULL || lib_win32_is_window_unicode(lib_window_win32_test_created));
    return lib_window_win32_test_created;
}
static lib_bool lib_window_win32_test_initial_popup;
lib_bool lib_window_test_retirement_initial_popup(void) { return lib_window_win32_test_initial_popup; }
static lib_win32_bool LIB_WIN32_WINAPI lib_window_win32_test_hide_window(lib_win32_hwnd window, lib_i32 command)
{
    lib_test_assert(command == LIB_WIN32_SW_SHOWNA);
    lib_win32_long_ptr style = lib_win32_get_window_long_ptr_a(window, LIB_WIN32_GWL_STYLE);
    lib_window_win32_test_initial_popup = (style & LIB_WIN32_WS_POPUP) != 0;
    return lib_win32_show_window(window, LIB_WIN32_SW_HIDE);
}
static lib_win32_bool LIB_WIN32_WINAPI lib_window_win32_test_no_foreground(lib_win32_hwnd window)
{ lib_test_assert(window == lib_window_win32_test_created); ++lib_window_win32_test_foreground_requests; return LIB_WIN32_TRUE; }
static lib_win32_hwnd LIB_WIN32_WINAPI lib_window_win32_test_no_focus(lib_win32_hwnd window)
{ lib_test_assert(window == lib_window_win32_test_created); ++lib_window_win32_test_focus_requests; return window; }
static lib_win32_hdc LIB_WIN32_WINAPI lib_window_win32_test_create_dc(lib_win32_hdc dc)
{ return lib_window_win32_test_scenario == 2 ? LIB_NULL : lib_win32_create_compatible_dc(dc); }
static void lib_window_win32_test_dispatch_input(void);
static lib_win32_dword LIB_WIN32_WINAPI lib_window_win32_test_controlled_wait(lib_win32_dword count, const lib_win32_handle *handles,
    lib_win32_bool all, lib_win32_dword timeout, lib_win32_dword mask)
{
    (void)count; (void)handles; (void)all; (void)mask; (void)timeout;
    lib_win32_set_event(lib_window_win32_test_waiting);
    lib_test_assert(lib_win32_wait_for_single_object(lib_window_win32_test_proceed, LIB_WIN32_INFINITE) == LIB_WIN32_WAIT_OBJECT_0);
    lib_window_win32_test_inject_output_failure=1;
    if (lib_window_win32_test_scenario == 1 || lib_window_win32_test_scenario == 6) return LIB_WIN32_WAIT_FAILED;
    if (lib_window_win32_test_scenario == 3) lib_win32_post_quit_message(0);
    if (lib_window_win32_test_scenario == 4) lib_test_assert(lib_win32_destroy_window(lib_window_win32_test_created));
    if (lib_window_win32_test_scenario == 7 || lib_window_win32_test_scenario == 8) lib_window_win32_test_dispatch_input();
    if ((lib_window_win32_test_scenario >= 10 && lib_window_win32_test_scenario <= 12) || lib_window_win32_test_scenario==20) lib_window_win32_test_paint_scenario();
    lib_win32_send_message_w(lib_window_win32_test_created, LIB_WIN32_WM_APP + 1, 0, 0);
    /* Production waits on stop at index zero; report queued Window work. */
    return LIB_WIN32_WAIT_OBJECT_0 + 1u;
}
#undef lib_win32_create_window_ex_w
#undef lib_win32_show_window
#undef lib_win32_set_foreground_window
#undef lib_win32_set_focus
#undef lib_win32_create_compatible_dc
#define lib_win32_create_window_ex_w lib_window_win32_test_create_window
#define lib_win32_show_window lib_window_win32_test_hide_window
#define lib_win32_set_foreground_window lib_window_win32_test_no_foreground
#define lib_win32_set_focus lib_window_win32_test_no_focus
#define lib_win32_create_compatible_dc lib_window_win32_test_create_dc
#undef lib_win32_invalidate_rect
#undef lib_win32_stretch_blt
#undef lib_win32_invert_rect
#undef lib_win32_begin_paint
#undef lib_win32_end_paint
#undef lib_win32_create_cursor
#define lib_win32_invalidate_rect lib_window_win32_test_invalidate
#define lib_win32_stretch_blt lib_window_win32_test_blit
#define lib_win32_invert_rect lib_window_win32_test_invert
#define lib_win32_begin_paint lib_window_win32_test_begin
#define lib_win32_end_paint lib_window_win32_test_end
#define lib_win32_create_cursor lib_window_win32_test_make_cursor
#undef lib_win32_destroy_cursor
#define lib_win32_destroy_cursor lib_window_win32_test_dispose_cursor
#undef lib_win32_send_notify_message_w
#define lib_win32_send_notify_message_w lib_window_win32_test_notify
#undef lib_win32_set_timer
#undef lib_win32_kill_timer
#define lib_win32_set_timer lib_window_win32_test_start_timer
#define lib_win32_kill_timer lib_window_win32_test_stop_timer
#undef lib_win32_msg_wait_for_multiple_objects
#define lib_win32_msg_wait_for_multiple_objects lib_window_win32_test_controlled_wait
#undef lib_win32_set_event
#define lib_win32_set_event lib_window_win32_test_startup_signal
#undef lib_win32_set_window_text_w
#define lib_win32_set_window_text_w lib_window_win32_test_set_title
static lib_bool lib_window_win32_test_fail_raster;
static lib_win32_bool lib_window_win32_test_flush_masks(void)
{
    return lib_win32_gdi_flush() && !lib_window_win32_test_fail_raster;
}
#undef lib_win32_gdi_flush
#define lib_win32_gdi_flush lib_window_win32_test_flush_masks
#include "lib/window/win32/presentation.c"

static lib_win32_dword LIB_WIN32_WINAPI lib_window_win32_test_join(lib_win32_handle worker, lib_win32_dword timeout)
{
    if (lib_window_win32_test_scenario == 24) {
        /* Release the blocked worker only when destroy commits to an unbounded join. */
        lib_test_assert(timeout == LIB_WIN32_INFINITE);
        lib_test_assert(lib_win32_wait_for_single_object(worker, 0u) == LIB_WIN32_WAIT_TIMEOUT);
        lib_test_assert(lib_win32_set_event(lib_window_win32_test_proceed));
    }
    return lib_win32_wait_for_single_object(worker, timeout);
}

#pragma push_macro("lib_win32_wait_for_single_object")
#undef lib_win32_wait_for_single_object
#define lib_win32_wait_for_single_object lib_window_win32_test_join
#include "lib/window/win32/component.c"
#pragma pop_macro("lib_win32_wait_for_single_object")

static void lib_window_win32_test_paint_scenario(void)
{
    lib_window *ctx=lib_window_win32_context(lib_window_win32_test_created);
    if (!ctx->surface.dc) return; /* First wake consumes the copied frame. */
    lib_win32_send_message_w(lib_window_win32_test_created,LIB_WIN32_WM_PAINT,0,0);
}


static void lib_window_win32_test_dispatch_input(void) { lib_window_win32_test_input_scenario(lib_window_win32_context(lib_window_win32_test_created)->context); }
void lib_window_test_retirement_close(void)
{ lib_win32_send_message_a(lib_window_win32_test_created, LIB_WIN32_WM_CLOSE, 0, 0); }

lib_window *lib_window_test_retirement_raster(lib_bool fail)
{
    static lib_window context;
    lib_window_win32_test_fail_raster = fail;
    return &context;
}

void lib_window_test_retirement_dispose_raster(lib_window *window)
{ lib_test_assert(lib_window_win32_destroy_surface(&window->masks) == LIB_STATUS_OK); }

void lib_window_test_retirement_setup(lib_i32 fault, void (*input)(void *))
{
    lib_window_win32_test_scenario = fault;
    lib_window_win32_test_input_scenario = input;
    lib_window_win32_test_foreground_requests = lib_window_win32_test_focus_requests = lib_window_win32_test_paint_ends = lib_window_win32_test_notification_attempts = 0u;
    lib_window_win32_test_inject_output_failure = 0;
    lib_window_win32_test_waiting = lib_win32_create_event_a(LIB_NULL, LIB_WIN32_TRUE, LIB_WIN32_FALSE, LIB_NULL);
    lib_window_win32_test_proceed = lib_win32_create_event_a(LIB_NULL, LIB_WIN32_TRUE, LIB_WIN32_FALSE, LIB_NULL);
    lib_test_assert(lib_window_win32_test_waiting && lib_window_win32_test_proceed);
}
lib_u32 lib_window_test_retirement_ready(void)
{
    lib_test_assert(lib_win32_wait_for_single_object(lib_window_win32_test_waiting, LIB_WIN32_INFINITE) == LIB_WIN32_WAIT_OBJECT_0);
    lib_test_assert(lib_window_win32_test_foreground_requests == lib_window_win32_test_focus_requests);
    return lib_window_win32_test_focus_requests;
}
void lib_window_test_retirement_proceed(void) { lib_win32_set_event(lib_window_win32_test_proceed); }
void lib_window_test_retirement_wait(lib_window *window)
{
    lib_window_win32_state *state = (lib_window_win32_state *)window;
    lib_test_assert(lib_win32_wait_for_single_object(state->worker, 5000u) == LIB_WIN32_WAIT_OBJECT_0);
    lib_test_assert(!lib_win32_is_window(lib_window_win32_test_created));
    /* An earlier wake can finish shutdown before the last sender runs. */
    if (lib_window_win32_test_scenario == 0)
        lib_test_assert(lib_window_notify(window) == LIB_STATUS_OK);
    if (lib_window_win32_test_scenario==10 || lib_window_win32_test_scenario==11) lib_test_assert(lib_window_win32_test_paint_ends>0);
}
void lib_window_test_retirement_dispose(void)
{
    lib_test_assert(!lib_win32_is_window(lib_window_win32_test_created));
    lib_win32_close_handle(lib_window_win32_test_waiting);
    lib_win32_close_handle(lib_window_win32_test_proceed);
}
