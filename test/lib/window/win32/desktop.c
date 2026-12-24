#include "../desktop_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/test_interface.h"
#include "lib/types/file_interface.h"
#include "lib/types/os_scalar_interface.h"
#include "lib/types/os_sync_interface.h"
#include "lib/types/os_window_interface.h"
#include "lib/types/os_process_interface.h"
#include "lib/types/os_console_interface.h"
static lib_win32_handle lib_window_win32_test_entered, lib_window_win32_test_exited, lib_window_win32_test_done, lib_window_win32_test_guard;
static lib_win32_hwnd lib_window_win32_test_captured;
static lib_win32_wndproc lib_window_win32_test_original;
static lib_win32_hwnd lib_window_win32_test_target;
static lib_win32_lresult LIB_WIN32_CALLBACK lib_window_win32_test_observe(lib_win32_hwnd w, lib_win32_uint m, lib_win32_wparam a, lib_win32_lparam b)
{
    if (m == LIB_WIN32_WM_ENTERSIZEMOVE || m == LIB_WIN32_WM_ENTERMENULOOP) lib_win32_set_event(lib_window_win32_test_entered);
    if (m == LIB_WIN32_WM_EXITSIZEMOVE || m == LIB_WIN32_WM_EXITMENULOOP) lib_win32_set_event(lib_window_win32_test_exited);
    return lib_win32_call_window_proc_w(lib_window_win32_test_original, w, m, a, b);
}
static lib_win32_bool LIB_WIN32_CALLBACK lib_window_win32_test_find_window(lib_win32_hwnd w, lib_win32_lparam unused)
{
    lib_win32_dword pid;
    wchar_t name[64];
    (void)unused;
    lib_win32_get_window_thread_process_id(w, &pid);
    if (pid == lib_win32_get_current_process_id() && lib_win32_get_class_name_w(w, name, 64) &&
        wcscmp(name, L"LibKvmWindow") == 0)
        lib_window_win32_test_target = w;
    return LIB_WIN32_TRUE;
}
static lib_win32_dword LIB_WIN32_WINAPI lib_window_win32_test_watchdog(void *p)
{
    (void)p;
    if (lib_win32_wait_for_single_object(lib_window_win32_test_done, 15000) != LIB_WIN32_WAIT_OBJECT_0)
        lib_win32_terminate_process(lib_win32_get_current_process(), 99);
    return 0;
}
static void lib_window_win32_test_send_checked(lib_win32_uint message, lib_win32_wparam value)
{
    lib_win32_dword_ptr result;
    lib_test_assert(lib_win32_send_message_timeout_w(lib_window_win32_test_target,message,value,0,
        LIB_WIN32_SMTO_ABORT_IF_HUNG,3000,&result));
}

void lib_window_test_desktop_console(lib_bool create)
{
    if (create) {
        (void)lib_win32_free_console();
        lib_test_assert(lib_win32_alloc_console());
    } else lib_test_assert(lib_win32_free_console());
}

void lib_window_test_desktop_locate(void)
{
    lib_window_win32_test_target = LIB_NULL;
    lib_win32_enum_windows(lib_window_win32_test_find_window, 0);
    lib_test_assert(lib_window_win32_test_target);
}

void lib_window_test_desktop_sample_capture(void) { lib_window_win32_test_captured = lib_win32_get_capture(); }
lib_bool lib_window_test_desktop_captured(void) { return lib_window_win32_test_captured == lib_window_win32_test_target; }
lib_bool lib_window_test_desktop_released(void) { return !lib_window_win32_test_captured; }
lib_bool lib_window_test_desktop_alive(void) { return lib_win32_is_window(lib_window_win32_test_target); }
lib_bool lib_window_test_desktop_double_clicks(void)
{ return !!(lib_win32_get_class_long_w(lib_window_win32_test_target, LIB_WIN32_GCL_STYLE) & LIB_WIN32_CS_DBLCLKS); }
lib_bool lib_window_test_desktop_popup(void)
{ return !!(lib_win32_get_window_long_ptr_a(lib_window_win32_test_target, LIB_WIN32_GWL_STYLE) & LIB_WIN32_WS_POPUP); }
void lib_window_test_desktop_middle_click(void)
{
    lib_window_win32_test_send_checked(LIB_WIN32_WM_MBUTTONDOWN, 0);
    lib_window_win32_test_send_checked(LIB_WIN32_WM_MBUTTONUP, 0);
}
void lib_window_test_desktop_close(void) { lib_window_win32_test_send_checked(LIB_WIN32_WM_CLOSE, 0); }
void lib_window_test_desktop_maximize(void) { lib_window_win32_test_send_checked(LIB_WIN32_WM_SYSCOMMAND, LIB_WIN32_SC_MAXIMIZE); }
void lib_window_test_desktop_zoom(void) { lib_window_win32_test_send_checked(LIB_WIN32_WM_NCLBUTTONDBLCLK, LIB_WIN32_HTCAPTION); }
void lib_window_test_desktop_wake(void) { lib_window_win32_test_send_checked(LIB_WIN32_WM_APP+1u, 0); }
lib_bool lib_window_test_desktop_zoomed(void) { return lib_win32_is_zoomed(lib_window_win32_test_target); }
lib_window_rect lib_window_test_desktop_rect(lib_bool client)
{
    lib_win32_rect r;
    lib_test_assert(client ? lib_win32_get_client_rect(lib_window_win32_test_target, &r) : lib_win32_get_window_rect(lib_window_win32_test_target, &r));
    return (lib_window_rect){r.left, r.top, r.right, r.bottom};
}
lib_u32 lib_window_test_desktop_screen(lib_bool width)
{ return lib_win32_get_system_metrics(width ? LIB_WIN32_SM_CXSCREEN : LIB_WIN32_SM_CYSCREEN); }
void lib_window_test_desktop_resize(lib_i32 width, lib_i32 height)
{
    lib_win32_rect outer, client;
    lib_test_assert(lib_win32_get_window_rect(lib_window_win32_test_target, &outer));
    lib_test_assert(lib_win32_get_client_rect(lib_window_win32_test_target, &client));
    lib_test_assert(lib_win32_set_window_pos(lib_window_win32_test_target, LIB_NULL, 0, 0,
        outer.right - outer.left - client.right + width,
        outer.bottom - outer.top - client.bottom + height,
        LIB_WIN32_SWP_NOMOVE | LIB_WIN32_SWP_NOZORDER | LIB_WIN32_SWP_NOACTIVATE));
}
void lib_window_test_desktop_drag(lib_bool start)
{ lib_window_win32_test_send_checked(start ? LIB_WIN32_WM_ENTERSIZEMOVE : LIB_WIN32_WM_EXITSIZEMOVE, 0); }

void lib_window_test_desktop_edges(void)
{
    for (lib_win32_wparam edge=LIB_WIN32_WMSZ_LEFT;edge<=LIB_WIN32_WMSZ_BOTTOMRIGHT;++edge) {
        lib_win32_rect outer, client;
        lib_win32_dword_ptr result;
        lib_test_assert(lib_win32_get_window_rect(lib_window_win32_test_target,&outer));
        lib_test_assert(lib_win32_get_client_rect(lib_window_win32_test_target,&client));
        lib_i32 dw=outer.right-outer.left-client.right;
        lib_i32 dh=outer.bottom-outer.top-client.bottom;
        outer=(lib_win32_rect){40,40,40+800+dw,40+600+dh};
        lib_test_assert(lib_win32_send_message_timeout_w(lib_window_win32_test_target,LIB_WIN32_WM_SIZING,edge,
            (lib_win32_lparam)&outer,LIB_WIN32_SMTO_ABORT_IF_HUNG,3000,&result) && result);
        lib_test_assert(lib_win32_set_window_pos(lib_window_win32_test_target,LIB_NULL,outer.left,outer.top,
            outer.right-outer.left,outer.bottom-outer.top,
            LIB_WIN32_SWP_NOZORDER|LIB_WIN32_SWP_NOACTIVATE));
        lib_test_assert(lib_win32_get_client_rect(lib_window_win32_test_target,&client));
        lib_bool horizontal=edge==LIB_WIN32_WMSZ_LEFT || edge==LIB_WIN32_WMSZ_RIGHT;
        lib_test_assert(client.right==(horizontal ? 800 : 960) &&
            client.bottom==(horizontal ? 500 : 600));
    }
}
void lib_window_test_desktop_check_work_area(void)
{
    lib_win32_monitorinfo info={.cbSize=sizeof(info)};
    lib_win32_rect outer;
    lib_test_assert(lib_win32_get_monitor_info_a(lib_win32_monitor_from_window(lib_window_win32_test_target,
        LIB_WIN32_MONITOR_DEFAULTTONEAREST),&info));
    lib_test_assert(lib_win32_get_window_rect(lib_window_win32_test_target,&outer));
    lib_test_assert(outer.left>=info.rcWork.left && outer.top>=info.rcWork.top &&
        outer.right<=info.rcWork.right && outer.bottom<=info.rcWork.bottom);
}
void lib_window_test_desktop_watch(void)
{
    lib_window_win32_test_entered = lib_win32_create_event_a(LIB_NULL, LIB_WIN32_TRUE, LIB_WIN32_FALSE, LIB_NULL);
    lib_window_win32_test_exited = lib_win32_create_event_a(LIB_NULL, LIB_WIN32_TRUE, LIB_WIN32_FALSE, LIB_NULL);
    lib_window_win32_test_done = lib_win32_create_event_a(LIB_NULL, LIB_WIN32_TRUE, LIB_WIN32_FALSE, LIB_NULL);
    lib_window_win32_test_guard = lib_win32_create_thread(LIB_NULL, 0, lib_window_win32_test_watchdog, LIB_NULL, 0, LIB_NULL);
    lib_test_assert(lib_window_win32_test_entered && lib_window_win32_test_exited && lib_window_win32_test_done && lib_window_win32_test_guard);
}
void lib_window_test_desktop_observe(void)
{
    lib_window_win32_test_original = (lib_win32_wndproc)lib_win32_set_window_long_ptr_w(lib_window_win32_test_target, LIB_WIN32_GWLP_WNDPROC, (lib_win32_long_ptr)lib_window_win32_test_observe);
}
void lib_window_test_desktop_enter_modal(lib_u32 i)
{
    const lib_win32_wparam commands[] = { LIB_WIN32_SC_SIZE | LIB_WIN32_WMSZ_RIGHT, LIB_WIN32_SC_MOVE, LIB_WIN32_SC_KEYMENU };
    lib_win32_dword_ptr result;
    lib_win32_reset_event(lib_window_win32_test_entered);
    lib_win32_reset_event(lib_window_win32_test_exited);
    lib_window_test_desktop_locate();
    lib_win32_minmaxinfo limits = {0};
    lib_test_assert(lib_win32_send_message_timeout_w(lib_window_win32_test_target, LIB_WIN32_WM_GETMINMAXINFO,
        0, (lib_win32_lparam)&limits, LIB_WIN32_SMTO_ABORT_IF_HUNG, 3000, &result));
    lib_test_assert(limits.ptMaxTrackSize.x == LIB_INT32_MAX &&
        limits.ptMaxTrackSize.y == LIB_INT32_MAX);
    lib_window_test_desktop_observe();
    lib_c_printf("modal case %u\n", i); lib_c_fflush(lib_c_stdout);
    lib_test_assert(lib_win32_post_message_w(lib_window_win32_test_target, LIB_WIN32_WM_SYSCOMMAND, commands[i], i == 2 ? ' ' : 0));
    lib_test_assert(lib_win32_wait_for_single_object(lib_window_win32_test_entered, 3000) == LIB_WIN32_WAIT_OBJECT_0);
}
void lib_window_test_desktop_check_title(const char *expected)
{
    char title[128];
    lib_win32_get_window_text_a(lib_window_win32_test_target, title, sizeof(title));
    lib_test_assert(lib_text_compare(title, expected) == 0);
}
void lib_window_test_desktop_check_exit(void)
{
    lib_test_assert(lib_win32_wait_for_single_object(lib_window_win32_test_exited, 0) == LIB_WIN32_WAIT_OBJECT_0);
}
void lib_window_test_desktop_unwatch(void)
{
    lib_win32_set_event(lib_window_win32_test_done); lib_test_assert(lib_win32_wait_for_single_object(lib_window_win32_test_guard, 3000) == LIB_WIN32_WAIT_OBJECT_0);
    lib_win32_close_handle(lib_window_win32_test_guard); lib_win32_close_handle(lib_window_win32_test_entered); lib_win32_close_handle(lib_window_win32_test_exited);
    lib_win32_close_handle(lib_window_win32_test_done);
}
