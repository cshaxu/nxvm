#include "lib/types/text_interface.h"
#include "lib/types/test_interface.h"
#include "lib/types/file_interface.h"
#include "lib/types/os_scalar_interface.h"
#include "lib/types/os_sync_interface.h"
#include "lib/types/os_window_interface.h"
#include "lib/types/os_process_interface.h"
#include "lib/kvm-window/window_interface.h"
#include "../fixtures/window_frame_interface.h"

static lib_win32_handle entered, exited, retired, done, acknowledged;
static lib_win32_wndproc original;
static lib_win32_hwnd target;
static lib_win32_long retire_count;
/* Worker writes the counters. Only an explicit ACK transfers a snapshot. */
static lib_u32 viewport_count, reports;
static lib_u64 viewport_source;

static lib_win32_lresult LIB_WIN32_CALLBACK observe(lib_win32_hwnd w, lib_win32_uint m, lib_win32_wparam a, lib_win32_lparam b)
{
    if (m == LIB_WIN32_WM_ENTERSIZEMOVE || m == LIB_WIN32_WM_ENTERMENULOOP) lib_win32_set_event(entered);
    if (m == LIB_WIN32_WM_EXITSIZEMOVE || m == LIB_WIN32_WM_EXITMENULOOP) lib_win32_set_event(exited);
    return lib_win32_call_window_proc_w(original, w, m, a, b);
}
static lib_win32_bool LIB_WIN32_CALLBACK find_window(lib_win32_hwnd w, lib_win32_lparam unused)
{
    lib_win32_dword pid;
    wchar_t name[64];
    (void)unused;
    lib_win32_get_window_thread_process_id(w, &pid);
    lib_win32_get_class_name_w(w, name, 64);
    if (pid == lib_win32_get_current_process_id() && wcscmp(name, L"LibKvmWindow") == 0)
        target = w;
    return LIB_WIN32_TRUE;
}
static lib_bool input(void *p, const kvm_input_event *e)
{
    (void)p;
    if (e->type == KVM_EVENT_WINDOW_VIEWPORT_CHANGED) ++viewport_count;
    if (e->type == KVM_EVENT_WINDOW_ACK) {
        reports = viewport_count;
        viewport_source = e->source_identity;
        return lib_win32_set_event(acknowledged) != 0;
    }
    if (e->type == KVM_EVENT_SOURCE_RETIRED) {
        lib_win32_interlocked_increment(&retire_count);
        lib_win32_set_event(retired);
    }
    return LIB_TRUE;
}
static void failed(void *p, lib_u64 id, lib_status s)
{ (void)p; (void)id; (void)s; lib_test_assert(!"unexpected component failure"); }
static lib_win32_dword LIB_WIN32_WINAPI watchdog(void *p)
{
    (void)p;
    if (lib_win32_wait_for_single_object(done, 15000) != LIB_WIN32_WAIT_OBJECT_0)
        lib_win32_terminate_process(lib_win32_get_current_process(), 99);
    return 0;
}
static void send_checked(lib_win32_uint message, lib_win32_wparam value)
{
    lib_win32_dword_ptr result;
    lib_test_assert(lib_win32_send_message_timeout_w(target,message,value,0,
        LIB_WIN32_SMTO_ABORT_IF_HUNG,3000,&result));
}
static void sync_window(kvm_window *window)
{
    lib_test_assert(kvm_window_request_ack(window) == LIB_STATUS_OK);
    lib_test_assert(lib_win32_wait_for_single_object(acknowledged, 3000) == LIB_WIN32_WAIT_OBJECT_0);
}

static void check_viewport(void)
{
    kvm_window_options options = { .component = {.input_sink=input, .failure_sink=failed},
        .initial_title="adaptive", .content_policy=KVM_WINDOW_CONTENT_ADAPTIVE,
        .initial_frozen=LIB_TRUE };
    kvm_window *window = LIB_NULL;
    kvm_frame_exchange *frames = LIB_NULL;
    kvm_window_frame_storage frame = {0};
    lib_win32_rect outer, client, restored;
    kvm_window_viewport view;
    lib_test_assert(kvm_window_create(&options, &window) == LIB_STATUS_OK);
    target = LIB_NULL;
    lib_win32_enum_windows(find_window, 0);
    lib_test_assert(target);
    lib_test_assert(kvm_frame_exchange_create(sizeof(frame), kvm_window_frame_retire,
        &frames) == LIB_STATUS_OK);
    lib_test_assert(lib_win32_get_window_rect(target, &outer));
    lib_test_assert(lib_win32_get_client_rect(target, &client));
    lib_test_assert(lib_win32_set_window_pos(target, LIB_NULL, 0, 0,
        outer.right - outer.left - client.right + 640,
        outer.bottom - outer.top - client.bottom + 400,
        LIB_WIN32_SWP_NOMOVE | LIB_WIN32_SWP_NOZORDER | LIB_WIN32_SWP_NOACTIVATE));
    sync_window(window);
    lib_test_assert(reports == 0u);
    lib_test_assert(kvm_window_set_frozen(window, LIB_FALSE) == LIB_STATUS_OK);
    sync_window(window);
    lib_test_assert(reports == 1u);
    lib_test_assert(!kvm_window_take_viewport(window, viewport_source + 1u, &view));
    lib_test_assert(lib_win32_get_window_rect(target, &outer));
    send_checked(LIB_WIN32_WM_ENTERSIZEMOVE, 0);
    /* Drag defers new reports without revoking the settled one. */
    lib_test_assert(kvm_window_take_viewport(window, viewport_source, &view));
    lib_test_assert(view.width == 640 && view.height == 400 && view.revision == 1u);
    lib_test_assert(!kvm_window_take_viewport(window, viewport_source, &view));

    for (lib_i32 i = 1; i <= 23; ++i)
        lib_test_assert(lib_win32_set_window_pos(target, LIB_NULL, 0, 0,
            outer.right - outer.left + i, outer.bottom - outer.top + 71,
            LIB_WIN32_SWP_NOMOVE | LIB_WIN32_SWP_NOZORDER | LIB_WIN32_SWP_NOACTIVATE));
    sync_window(window);
    lib_test_assert(reports == 1u);
    send_checked(LIB_WIN32_WM_EXITSIZEMOVE, 0);
    sync_window(window);
    lib_test_assert(reports == 2u && kvm_window_take_viewport(window, viewport_source, &view));
    lib_test_assert(view.width == 663 && view.height == 471 && view.revision == 2u);
    lib_test_assert(kvm_window_frame_prepare_graphics(&frame, 800, 600, 800) == LIB_STATUS_OK);
    lib_test_assert(test_window_frame(window, frames, &frame.frame) == LIB_STATUS_OK);
    sync_window(window);
    lib_test_assert(lib_win32_get_client_rect(target, &client));
    lib_test_assert(client.right == 663 && client.bottom == 471 && reports == 2u);

    /* Two settled changes before the owner reads the first notification. */
    lib_test_assert(lib_win32_get_window_rect(target, &outer));
    send_checked(LIB_WIN32_WM_NCLBUTTONDBLCLK, LIB_WIN32_HTCAPTION);
    lib_test_assert(lib_win32_is_zoomed(target));
    send_checked(LIB_WIN32_WM_NCLBUTTONDBLCLK, LIB_WIN32_HTCAPTION);
    sync_window(window);
    lib_test_assert(!lib_win32_is_zoomed(target));
    lib_test_assert(lib_win32_get_window_rect(target, &restored));
    lib_test_assert(restored.left == outer.left && restored.top == outer.top &&
        restored.right == outer.right && restored.bottom == outer.bottom);
    lib_test_assert(reports == 3u && kvm_window_take_viewport(window, viewport_source, &view));
    lib_test_assert(view.width == 663 && view.height == 471 && view.revision >= 4u);

    send_checked(LIB_WIN32_WM_SYSCOMMAND, LIB_WIN32_SC_MAXIMIZE);
    lib_test_assert(lib_win32_is_zoomed(target));
    lib_test_assert(kvm_window_set_frozen(window, LIB_TRUE) == LIB_STATUS_OK);
    sync_window(window);
    lib_test_assert(reports == 4u && !kvm_window_take_viewport(window, viewport_source, &view));
    lib_test_assert(kvm_window_set_frozen(window, LIB_FALSE) == LIB_STATUS_OK);
    sync_window(window);
    lib_test_assert(reports == 5u && kvm_window_take_viewport(window, viewport_source, &view));
    lib_test_assert(lib_win32_get_client_rect(target, &client));
    lib_test_assert(view.width == (lib_u32)client.right && view.height == (lib_u32)client.bottom);
    kvm_window_frame_release(&frame);
    lib_test_assert(kvm_window_destroy(window) == LIB_STATUS_OK);
    kvm_frame_exchange_destroy(frames);
}

static void check_frame_scale(void)
{
    kvm_window *window=LIB_NULL;
    kvm_window_options options={.component={.input_sink=input,.failure_sink=failed},
        .initial_title="oversized-scale"};
    kvm_frame_exchange *frames=LIB_NULL;
    kvm_window_frame_storage frame={0};
    lib_win32_rect client;
    lib_u32 width=(lib_u32)lib_win32_get_system_metrics(LIB_WIN32_SM_CXSCREEN)+200u;
    lib_u32 height=(lib_u32)lib_win32_get_system_metrics(LIB_WIN32_SM_CYSCREEN)+200u;
    lib_test_assert(kvm_window_create(&options, &window)==LIB_STATUS_OK);
    target=LIB_NULL;
    lib_win32_enum_windows(find_window,0); lib_test_assert(target);
    original=(lib_win32_wndproc)lib_win32_set_window_long_ptr_w(target,LIB_WIN32_GWLP_WNDPROC,(lib_win32_long_ptr)observe);
    lib_test_assert(kvm_frame_exchange_create(sizeof(frame), kvm_window_frame_retire,
        &frames)==LIB_STATUS_OK);
    lib_test_assert(kvm_window_frame_prepare_graphics(&frame,width,height,width)==LIB_STATUS_OK);
    lib_test_assert(test_window_frame(window,frames,&frame.frame)==LIB_STATUS_OK);
    send_checked(LIB_WIN32_WM_APP+1u,0);
    send_checked(LIB_WIN32_WM_NCLBUTTONDBLCLK,LIB_WIN32_HTCAPTION);
    lib_test_assert(lib_win32_get_client_rect(target,&client));
    lib_test_assert(client.right==(lib_i32)width && client.bottom==(lib_i32)height);
    for(lib_u32 i=0;i<6u;++i) {
        if(i%2u) lib_test_assert(kvm_window_frame_prepare_graphics(&frame,width,height,width)==LIB_STATUS_OK);
        else {
            lib_test_assert(kvm_window_frame_prepare_text(&frame,80u,25u,80u)==LIB_STATUS_OK);
            frame.data.text->base.font_height=16u;
        }
        lib_test_assert(test_window_frame(window,frames,&frame.frame)==LIB_STATUS_OK);
        send_checked(LIB_WIN32_WM_APP+1u,0);
        lib_test_assert(lib_win32_get_client_rect(target,&client));
        lib_test_assert(client.right==(i%2u ? (lib_i32)width : 640) &&
            client.bottom==(i%2u ? (lib_i32)height : 400));
    }
    /* Exercise all eight native edge notifications through the real Window,
       then let SetWindowPos deliver the resulting WM_SIZE synchronously. */
    lib_test_assert(kvm_window_frame_prepare_graphics(&frame,640u,400u,640u)==LIB_STATUS_OK);
    lib_test_assert(test_window_frame(window,frames,&frame.frame)==LIB_STATUS_OK);
    send_checked(LIB_WIN32_WM_APP+1u,0);
    for (lib_win32_wparam edge=LIB_WIN32_WMSZ_LEFT;edge<=LIB_WIN32_WMSZ_BOTTOMRIGHT;++edge) {
        lib_win32_rect outer;
        lib_win32_dword_ptr result;
        lib_test_assert(lib_win32_get_window_rect(target,&outer));
        lib_test_assert(lib_win32_get_client_rect(target,&client));
        lib_i32 dw=outer.right-outer.left-client.right;
        lib_i32 dh=outer.bottom-outer.top-client.bottom;
        outer=(lib_win32_rect){40,40,40+800+dw,40+600+dh};
        lib_test_assert(lib_win32_send_message_timeout_w(target,LIB_WIN32_WM_SIZING,edge,
            (lib_win32_lparam)&outer,LIB_WIN32_SMTO_ABORT_IF_HUNG,3000,&result) && result);
        lib_test_assert(lib_win32_set_window_pos(target,LIB_NULL,outer.left,outer.top,
            outer.right-outer.left,outer.bottom-outer.top,
            LIB_WIN32_SWP_NOZORDER|LIB_WIN32_SWP_NOACTIVATE));
        lib_test_assert(lib_win32_get_client_rect(target,&client));
        lib_bool horizontal=edge==LIB_WIN32_WMSZ_LEFT || edge==LIB_WIN32_WMSZ_RIGHT;
        lib_test_assert(client.right==(horizontal ? 800 : 960) &&
            client.bottom==(horizontal ? 500 : 600));
    }
    send_checked(LIB_WIN32_WM_SYSCOMMAND,LIB_WIN32_SC_MAXIMIZE);
    {
        lib_win32_monitorinfo info={.cbSize=sizeof(info)};
        lib_win32_rect outer;
        lib_test_assert(lib_win32_get_monitor_info_a(lib_win32_monitor_from_window(target,
            LIB_WIN32_MONITOR_DEFAULTTONEAREST),&info));
        lib_test_assert(lib_win32_get_window_rect(target,&outer));
        lib_test_assert(outer.left>=info.rcWork.left && outer.top>=info.rcWork.top &&
            outer.right<=info.rcWork.right && outer.bottom<=info.rcWork.bottom);
    }
    send_checked(LIB_WIN32_WM_NCLBUTTONDBLCLK,LIB_WIN32_HTCAPTION);
    lib_test_assert(lib_win32_get_client_rect(target,&client) && client.right==640 && client.bottom==400);
    sync_window(window);
    lib_test_assert(reports == 0u);
    kvm_window_frame_release(&frame);
    /* The Window borrows the exchange until destroy. */
    lib_test_assert(kvm_window_destroy(window)==LIB_STATUS_OK);
    kvm_frame_exchange_destroy(frames);
}
int main(void)
{
    const lib_win32_wparam commands[] = { LIB_WIN32_SC_SIZE | LIB_WIN32_WMSZ_RIGHT, LIB_WIN32_SC_MOVE, LIB_WIN32_SC_KEYMENU };
    entered = lib_win32_create_event_a(LIB_NULL, LIB_WIN32_TRUE, LIB_WIN32_FALSE, LIB_NULL);
    exited = lib_win32_create_event_a(LIB_NULL, LIB_WIN32_TRUE, LIB_WIN32_FALSE, LIB_NULL);
    retired = lib_win32_create_event_a(LIB_NULL, LIB_WIN32_TRUE, LIB_WIN32_FALSE, LIB_NULL);
    done = lib_win32_create_event_a(LIB_NULL, LIB_WIN32_TRUE, LIB_WIN32_FALSE, LIB_NULL);
    lib_win32_handle guard = lib_win32_create_thread(LIB_NULL, 0, watchdog, LIB_NULL, 0, LIB_NULL);
    lib_test_assert(entered && exited && retired && done && guard);
    acknowledged = lib_win32_create_event_a(LIB_NULL, LIB_WIN32_FALSE, LIB_WIN32_FALSE, LIB_NULL);
    lib_test_assert(acknowledged);
    check_frame_scale();
    check_viewport();
    for (lib_u32 i = 0; i < sizeof(commands)/sizeof(commands[0]); ++i) {
        kvm_window *w = LIB_NULL;
        kvm_window_options o = { 0 };
        char title[128];
        lib_win32_dword_ptr result;
        lib_win32_reset_event(entered); lib_win32_reset_event(exited); lib_win32_reset_event(retired);
        retire_count = 0; target = LIB_NULL;
        o.component.input_sink = input; o.component.failure_sink = failed;
        o.initial_title = "modal-before";
        lib_test_assert(kvm_window_create(&o, &w) == LIB_STATUS_OK);
        lib_win32_enum_windows(find_window, 0); lib_test_assert(target);
        lib_win32_minmaxinfo limits = {0};
        lib_test_assert(lib_win32_send_message_timeout_w(target, LIB_WIN32_WM_GETMINMAXINFO,
            0, (lib_win32_lparam)&limits, LIB_WIN32_SMTO_ABORT_IF_HUNG, 3000, &result));
        lib_test_assert(limits.ptMaxTrackSize.x == LIB_INT32_MAX &&
            limits.ptMaxTrackSize.y == LIB_INT32_MAX);
        original = (lib_win32_wndproc)lib_win32_set_window_long_ptr_w(target, LIB_WIN32_GWLP_WNDPROC, (lib_win32_long_ptr)observe);
        lib_c_printf("modal case %u\n", i); lib_c_fflush(lib_c_stdout);
        lib_test_assert(lib_win32_post_message_w(target, LIB_WIN32_WM_SYSCOMMAND, commands[i], i == 2 ? ' ' : 0));
        lib_test_assert(lib_win32_wait_for_single_object(entered, 3000) == LIB_WIN32_WAIT_OBJECT_0);
        /* The host may leave a synthetic move/size/menu loop immediately when
         * no physical input follows.  Entering the loop is the contract; a
         * cursor-timer delay is not.  Control delivery remains valid through
         * either the native loop or the ordinary queue that follows it. */
        lib_test_assert(kvm_window_set_frozen(w, LIB_TRUE) == LIB_STATUS_OK);
        lib_test_assert(kvm_window_set_title(w, "modal-after") == LIB_STATUS_OK);
        lib_test_assert(kvm_window_request_ack(w) == LIB_STATUS_OK);
        lib_test_assert(lib_win32_wait_for_single_object(acknowledged, 3000) == LIB_WIN32_WAIT_OBJECT_0);
        lib_win32_get_window_text_a(target, title, sizeof(title));
        lib_test_assert(lib_text_compare(title, "modal-after") == 0);
        /* STOP must unwind the nested loop without an external cancel/Enter. */
        lib_test_assert(kvm_window_destroy(w)==LIB_STATUS_OK);
        lib_test_assert(lib_win32_wait_for_single_object(exited, 0) == LIB_WIN32_WAIT_OBJECT_0);
        lib_test_assert(lib_win32_wait_for_single_object(retired, 0) == LIB_WIN32_WAIT_OBJECT_0);
        lib_test_assert(retire_count == 1 && !lib_win32_is_window(target));
    }
    lib_win32_set_event(done); lib_test_assert(lib_win32_wait_for_single_object(guard, 3000) == LIB_WIN32_WAIT_OBJECT_0);
    lib_win32_close_handle(guard); lib_win32_close_handle(entered); lib_win32_close_handle(exited);
    lib_win32_close_handle(acknowledged);
    lib_win32_close_handle(retired); lib_win32_close_handle(done);
    return 0;
}
