#include "../../fixtures/window_frame_interface.h"
static kvm_frame_exchange *frames;
#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/test_interface.h"
#include "lib/types/os_scalar_interface.h"
#include "kvm/window/window.h"
#include "lib/types/os_window_interface.h"
#include "lib/types/os_sync_interface.h"
#include "../../../lib/fixtures/lifetime_interface.h"

static lib_u32 closed_handles;
static lib_win32_dword LIB_WIN32_WINAPI idle_worker(void *opaque);
static lib_win32_handle LIB_WIN32_WINAPI create_idle_thread(lib_win32_security_attributes *security,
    lib_size stack, lib_win32_thread_start_routine entry, void *opaque, lib_win32_dword flags,
    lib_win32_dword *identity)
{
    (void)entry;
    return lib_win32_create_thread(security, stack, idle_worker, opaque, flags, identity);
}
static lib_win32_dword LIB_WIN32_WINAPI startup_wait(lib_win32_dword count,
    const lib_win32_handle *handles, lib_win32_bool all, lib_win32_dword timeout)
{
    (void)count; (void)handles; (void)all; (void)timeout;
    return lifetime_fault >= 3u ? LIB_WIN32_WAIT_OBJECT_0 : LIB_WIN32_WAIT_FAILED;
}
static lib_win32_bool LIB_WIN32_WINAPI terminal_signal(lib_win32_handle event)
{
    if (lifetime_fault == 1u || lifetime_fault == 3u) return LIB_WIN32_FALSE;
    return lib_win32_set_event(event);
}
static lib_win32_dword LIB_WIN32_WINAPI terminal_wait(lib_win32_handle worker, lib_win32_dword timeout)
{
    if (lifetime_fault == 2u || lifetime_fault == 4u) return LIB_WIN32_WAIT_FAILED;
    return lib_win32_wait_for_single_object(worker, timeout);
}
static void wait_idle_stop(lib_win32_handle stop)
{
    lib_test_assert(lib_win32_wait_for_single_object(stop, LIB_WIN32_INFINITE) == LIB_WIN32_WAIT_OBJECT_0);
}
static lib_win32_bool LIB_WIN32_WINAPI close_worker_handle(lib_win32_handle handle)
{
    ++closed_handles;
    lib_test_assert(lib_win32_close_handle(handle));
    return lifetime_fault == 5u ? LIB_WIN32_FALSE : LIB_WIN32_TRUE;
}
#undef lib_win32_create_thread
#define lib_win32_create_thread create_idle_thread
#undef lib_win32_wait_for_multiple_objects
#define lib_win32_wait_for_multiple_objects startup_wait
#undef lib_win32_set_event
#define lib_win32_set_event terminal_signal
#undef lib_win32_wait_for_single_object
#define lib_win32_wait_for_single_object terminal_wait
#undef lib_win32_close_handle
#define lib_win32_close_handle close_worker_handle

static lib_win32_hwnd owner, focused;
static lib_win32_rect client = {0,0,640,480}, clipped;
static lib_bool clip_to_desktop, sizing_messages, clip_query_fails;
static lib_i32 minimum_client_width;
static lib_win32_point origin = {100,200};
static lib_win32_raw_input raw_record;
static lib_win32_raw_input_device raw_binding;
static lib_u32 raw_reads, raw_registrations, raw_removals;
static lib_i32 raw_read_ok=1, raw_register_ok=1, raw_query_ok=1, raw_remove_ok=1;
static lib_win32_uint raw_size=sizeof(lib_win32_raw_input);
static lib_i32 desktop_width=65535, desktop_height=65535;
static lib_bool registration_locked;
static base_sync_event *registration_entered, *registration_continue, *registration_attempt;
static void registration_lock(lib_win32_srwlock *lock)
{
    if (registration_attempt != LIB_NULL)
        lib_test_assert(base_sync_event_signal(registration_attempt) == LIB_STATUS_OK);
    lib_win32_acquire_srwlock_exclusive(lock);
    registration_locked = LIB_TRUE;
}
static void registration_unlock(lib_win32_srwlock *lock)
{
    registration_locked = LIB_FALSE;
    lib_win32_release_srwlock_exclusive(lock);
}
static lib_win32_uint LIB_WIN32_WINAPI query_raw(lib_win32_raw_input_device *d,lib_win32_uint *count,lib_win32_uint size)
{
    lib_test_assert(registration_locked);
    lib_test_assert(size==sizeof(*d));
    if (!raw_query_ok) return (lib_win32_uint)-1;
    lib_win32_uint needed=raw_binding.usUsage ? 1u : 0u;
    if (!d) { *count=needed; return 0; }
    lib_test_assert(*count>=needed);
    if (needed) *d=raw_binding;
    return needed;
}
static lib_win32_bool LIB_WIN32_WINAPI register_raw(const lib_win32_raw_input_device *d,lib_win32_uint count,lib_win32_uint size)
{
    lib_test_assert(registration_locked);
    lib_test_assert(count==1 && size==sizeof(*d) && d->usUsagePage==1 && d->usUsage==2);
    if (d->dwFlags==LIB_WIN32_RIDEV_REMOVE) {
        lib_test_assert(!d->hwndTarget); ++raw_removals;
        if (!raw_remove_ok) return LIB_WIN32_FALSE;
        raw_binding=(lib_win32_raw_input_device){0};
    } else {
        lib_test_assert(d->dwFlags==0 && d->hwndTarget==(lib_win32_hwnd)1); ++raw_registrations;
        if (!raw_register_ok) return LIB_WIN32_FALSE;
        if (registration_entered != LIB_NULL) {
            lib_test_assert(base_sync_event_signal(registration_entered) == LIB_STATUS_OK);
            lib_test_assert(base_sync_event_wait(registration_continue, 5000u) == BASE_SYNC_WAIT_SIGNALED);
        }
        raw_binding=*d;
    }
    return LIB_WIN32_TRUE;
}
static lib_win32_uint LIB_WIN32_WINAPI read_raw(lib_win32_hraw_input h,lib_win32_uint command,lib_win32_lpvoid data,lib_win32_uint *size,lib_win32_uint header)
{
    lib_test_assert(h==(lib_win32_hraw_input)1 && command==LIB_WIN32_RID_INPUT && *size==sizeof(lib_win32_raw_input));
    lib_test_assert(header==sizeof(lib_win32_raw_input_header)); ++raw_reads;
    if (!raw_read_ok) return (lib_win32_uint)-1;
    *(lib_win32_raw_input *)data=raw_record; return raw_size;
}
static lib_i32 LIB_WIN32_WINAPI metrics(lib_i32 index)
{
    lib_test_assert(index==LIB_WIN32_SM_CXSCREEN || index==LIB_WIN32_SM_CYSCREEN ||
        index==LIB_WIN32_SM_CXVIRTUALSCREEN || index==LIB_WIN32_SM_CYVIRTUALSCREEN);
    return index==LIB_WIN32_SM_CXSCREEN || index==LIB_WIN32_SM_CXVIRTUALSCREEN ? desktop_width : desktop_height;
}
static lib_win32_bool LIB_WIN32_WINAPI get_clip(lib_win32_rect *r) { if(clip_query_fails) return LIB_WIN32_FALSE; *r=clipped; return LIB_WIN32_TRUE; }
static lib_u32 releases, clips, events, input_resets;
static lib_bool reject_input;
static lib_i32 release_ok=1, focus_ok=1, capture_ok=1;
static lib_bool lose_focus_on_capture, replace_capture;
static lib_u32 focus_requests, foreground_requests;
static lib_i32 clip_ok = 1, resize_ok = 1, title_ok = 1, client_ok = 1;
static lib_win32_dword ticks;
static lib_u32 timer_starts, timer_stops;
static lib_i32 timer_ok = 1;
static lib_win32_uint_ptr LIB_WIN32_WINAPI start_timer(lib_win32_hwnd w,lib_win32_uint_ptr id,lib_win32_uint ms,lib_win32_timer_proc fn)
{ (void)w; lib_test_assert(id==1 && ms==250 && !fn); ++timer_starts; return timer_ok ? id : 0; }
static lib_win32_bool LIB_WIN32_WINAPI stop_timer(lib_win32_hwnd w,lib_win32_uint_ptr id)
{ (void)w; lib_test_assert(id==1); ++timer_stops; return timer_ok; }
static lib_i32 selection_ok;
static lib_u32 cleanup_fault, deleted_cursors;
static lib_u32 selections, deleted_bitmaps, deleted_dcs;
static lib_u32 surface_bits[64];
static lib_u8 painted[128];
static lib_i32 paint_x, paint_y;
static lib_u32 margins;
static lib_bool fail_margin;
static lib_win32_bool LIB_WIN32_WINAPI paint_margin(lib_win32_hdc dc, lib_i32 x, lib_i32 y,
    lib_i32 w, lib_i32 h, lib_win32_dword operation)
{
    (void)dc;
    lib_test_assert(operation == LIB_WIN32_BLACKNESS);
    lib_test_assert(w > 0 && h > 0);
    lib_test_assert(x + w <= paint_x || x >= paint_x + 8 ||
        y + h <= paint_y || y >= paint_y + 16);
    ++margins;
    return !fail_margin;
}
static lib_win32_bool LIB_WIN32_WINAPI paint_body(lib_win32_hdc dc, lib_i32 x, lib_i32 y,
    lib_i32 w, lib_i32 h, lib_win32_hdc source, lib_i32 sx, lib_i32 sy,
    lib_i32 sw, lib_i32 sh, lib_win32_dword operation)
{
    (void)dc; (void)source; (void)sx; (void)sy; (void)sw; (void)sh; (void)operation;
    lib_test_assert(x == paint_x && y == paint_y && w == 8 && h == 16);
    lib_memory_set(painted, 0, sizeof(painted));
    return LIB_WIN32_TRUE;
}
static lib_win32_bool LIB_WIN32_WINAPI paint_cursor(lib_win32_hdc dc, const lib_win32_rect *r)
{
    (void)dc;
    lib_test_assert(r->left >= paint_x && r->right <= paint_x + 8 &&
        r->top >= paint_y && r->bottom <= paint_y + 16);
    for (lib_i32 y = r->top; y < r->bottom; ++y)
        for (lib_i32 x = r->left; x < r->right; ++x) painted[(y - paint_y) * 8 + x - paint_x] ^= 1u;
    return LIB_WIN32_TRUE;
}
static lib_win32_hdc LIB_WIN32_WINAPI surface_dc(lib_win32_hwnd w) { (void)w; return (lib_win32_hdc)1; }
static lib_win32_hdc LIB_WIN32_WINAPI compatible_dc(lib_win32_hdc d) { (void)d; return (lib_win32_hdc)2; }
static lib_win32_hbitmap LIB_WIN32_WINAPI bitmap(lib_win32_hdc d,const lib_win32_bitmapinfo *i,lib_win32_uint u,void **p,lib_win32_handle s,lib_win32_dword o)
{ (void)d;(void)i;(void)u;(void)s;(void)o;*p=surface_bits;return (lib_win32_hbitmap)3; }
static lib_i32 LIB_WIN32_WINAPI release_dc(lib_win32_hwnd w,lib_win32_hdc d) { (void)w;(void)d;return 1; }
static lib_win32_hgdiobj LIB_WIN32_WINAPI select_bitmap(lib_win32_hdc d,lib_win32_hgdiobj o)
{ (void)d;lib_test_assert(o==(lib_win32_hgdiobj)3 || o==(lib_win32_hgdiobj)4);++selections;return selection_ok ? (lib_win32_hgdiobj)4 : LIB_NULL; }
static lib_win32_bool LIB_WIN32_WINAPI delete_bitmap(lib_win32_hgdiobj o) { lib_test_assert(o==(lib_win32_hgdiobj)3);++deleted_bitmaps;return cleanup_fault!=2u; }
static lib_win32_bool LIB_WIN32_WINAPI delete_dc(lib_win32_hdc d) { lib_test_assert(d==(lib_win32_hdc)2);++deleted_dcs;return cleanup_fault!=1u; }
static lib_win32_bool LIB_WIN32_WINAPI delete_cursor(lib_win32_hcursor c) { lib_test_assert(c==(lib_win32_hcursor)5);++deleted_cursors;return cleanup_fault!=3u; }
static lib_win32_dword LIB_WIN32_WINAPI clock_tick(void) { return ticks; }
static lib_u32 invalidations;
static lib_u32 full_invalidations;
static lib_win32_rect invalidated, previous_invalidated;
static lib_win32_bool LIB_WIN32_WINAPI invalidate(lib_win32_hwnd w,const lib_win32_rect *r,lib_win32_bool erase)
{ (void)w;lib_test_assert(!erase);++invalidations;previous_invalidated=invalidated;if(r)invalidated=*r;else ++full_invalidations;return LIB_WIN32_TRUE; }
static void *context;
static void notify_loss(void);
static lib_bool contend_on_callback;
static void check_callback_contention(void);
static lib_i32 reenter_title;
static void title_notification(void);
static lib_win32_hwnd LIB_WIN32_WINAPI get_capture(void) { return owner; }
static lib_win32_hwnd LIB_WIN32_WINAPI set_capture(lib_win32_hwnd w)
{
    lib_win32_hwnd old=owner;
    if(capture_ok)owner=w;
    if(lose_focus_on_capture)focused=LIB_NULL;
    if(replace_capture)owner=(lib_win32_hwnd)2;
    return old;
}
static lib_win32_bool LIB_WIN32_WINAPI release_capture(void)
{ ++releases; owner=LIB_NULL; check_callback_contention(); notify_loss(); return release_ok; }
static lib_win32_hwnd LIB_WIN32_WINAPI set_focus(lib_win32_hwnd w) { ++focus_requests; check_callback_contention(); if(focus_ok)focused=w; return w; }
static lib_win32_bool LIB_WIN32_WINAPI foreground(lib_win32_hwnd w) { (void)w; ++foreground_requests; return LIB_WIN32_TRUE; }
static lib_win32_hwnd LIB_WIN32_WINAPI get_focus(void) { return focused; }
static lib_win32_bool LIB_WIN32_WINAPI clip(const lib_win32_rect *r)
{
    ++clips;
    if (r) {
        clipped=*r;
        if (clip_to_desktop) {
            if (clipped.left < 0) clipped.left=0;
            if (clipped.top < 0) clipped.top=0;
            if (clipped.right > 600) clipped.right=600;
            if (clipped.bottom > 500) clipped.bottom=500;
        }
    }
    return r ? clip_ok : LIB_WIN32_TRUE;
}
static lib_win32_bool LIB_WIN32_WINAPI get_client(lib_win32_hwnd w, lib_win32_rect *r)
{ (void)w; if (!client_ok) return LIB_WIN32_FALSE; *r=client; return LIB_WIN32_TRUE; }
static lib_win32_bool LIB_WIN32_WINAPI to_screen(lib_win32_hwnd w, lib_win32_point *p)
{ (void)w; p->x+=origin.x; p->y+=origin.y; return LIB_WIN32_TRUE; }
static lib_win32_hcursor selected_cursor;
static lib_win32_hcursor LIB_WIN32_WINAPI cursor(lib_win32_hcursor c) { selected_cursor = c; return c; }
static lib_win32_long_ptr LIB_WIN32_WINAPI get_context(lib_win32_hwnd w, lib_i32 index)
{ (void)w; return index==LIB_WIN32_GWLP_USERDATA ? (lib_win32_long_ptr)context : 0; }
static lib_win32_long_ptr fullscreen_style;
static lib_win32_long_ptr LIB_WIN32_WINAPI change_style(lib_win32_hwnd w,
    lib_i32 index, lib_win32_long_ptr style)
{
    (void)w;
    lib_test_assert(index == LIB_WIN32_GWL_STYLE);
    fullscreen_style = style;
    return 1;
}
static lib_win32_bool LIB_WIN32_WINAPI save_placement(lib_win32_hwnd w, lib_win32_window_placement *placement)
{
    (void)w;
    lib_test_assert(placement->length == sizeof(*placement));
    placement->rcNormalPosition = client;
    return LIB_WIN32_TRUE;
}
static lib_win32_bool LIB_WIN32_WINAPI restore_placement(lib_win32_hwnd w, const lib_win32_window_placement *placement)
{
    (void)w;
    client = placement->rcNormalPosition;
    return LIB_WIN32_TRUE;
}
static lib_win32_rect sized;
static lib_bool native_zoomed, native_arranged, arranged_available=LIB_TRUE;
static lib_bool native_minimized;
static lib_win32_bool LIB_WIN32_WINAPI is_zoomed(lib_win32_hwnd w)
{ (void)w; return native_zoomed; }
static lib_win32_bool LIB_WIN32_WINAPI is_iconic(lib_win32_hwnd w)
{ (void)w; return native_minimized; }
static lib_win32_bool LIB_WIN32_WINAPI is_arranged(lib_win32_hwnd w)
{ (void)w; return native_arranged; }
static lib_win32_farproc LIB_WIN32_WINAPI get_proc(lib_win32_hinstance module,
    lib_win32_lpcstr name)
{
    union { lib_win32_farproc address; lib_win32_is_window_arranged_proc call; } value;
    (void)module;
    if (lib_text_compare(name, "GetDpiForWindow") == 0) return LIB_NULL;
    lib_test_assert(lib_text_compare(name,"IsWindowArranged")==0);
    value.call = arranged_available ? is_arranged : LIB_NULL;
    return value.address;
}
static lib_win32_bool LIB_WIN32_WINAPI show_window(lib_win32_hwnd w,lib_i32 command)
{ (void)w; lib_test_assert(command==LIB_WIN32_SW_RESTORE); native_zoomed=native_arranged=LIB_FALSE; return LIB_WIN32_TRUE; }
static void size_notification(void);
static lib_u32 *shrink_on_resize;
static lib_u32 default_messages;
static lib_win32_lresult LIB_WIN32_WINAPI default_message(lib_win32_hwnd w,
    lib_win32_uint message, lib_win32_wparam wp, lib_win32_lparam lp)
{ (void)w; (void)message; (void)wp; (void)lp; ++default_messages; return 0; }
static lib_win32_bool LIB_WIN32_WINAPI resize(lib_win32_hwnd w, lib_win32_hwnd after, lib_i32 x,lib_i32 y,lib_i32 cx,lib_i32 cy,lib_win32_uint f)
{
    (void)w;(void)after;(void)x;(void)y;(void)f;
    if (f & LIB_WIN32_SWP_FRAMECHANGED) {
        if (!(f & LIB_WIN32_SWP_NOSIZE)) {
            lib_test_assert(x == -1024 && y == 0);
            client = (lib_win32_rect){ 0, 0, cx, cy };
        }
        size_notification();
        return resize_ok;
    }
    sized=(lib_win32_rect){0,0,cx,cy};
    if (resize_ok && sizing_messages) {
        client=(lib_win32_rect){0,0,cx-16,cy-39};
        if (client.right < minimum_client_width) client.right = minimum_client_width;
        size_notification();
        if (shrink_on_resize) *shrink_on_resize = 1;
    }
    return resize_ok;
}
static lib_win32_bool LIB_WIN32_WINAPI get_outer(lib_win32_hwnd w, lib_win32_rect *r)
{ (void)w; *r=(lib_win32_rect){0,0,client.right+16,client.bottom+39}; return LIB_WIN32_TRUE; }
static lib_win32_bool LIB_WIN32_WINAPI adjust_outer(lib_win32_rect *r, lib_win32_dword s,
    lib_win32_bool menu, lib_win32_dword ex)
{ (void)s;(void)menu;(void)ex;r->right+=16;r->bottom+=39;return LIB_WIN32_TRUE; }
static lib_win32_hmonitor LIB_WIN32_WINAPI monitor_for_window(lib_win32_hwnd w, lib_win32_dword flags)
{ (void)w;(void)flags;return (lib_win32_hmonitor)1; }
static lib_win32_bool LIB_WIN32_WINAPI get_monitor(lib_win32_hmonitor m, lib_win32_monitorinfo *info)
{ (void)m;info->rcMonitor=(lib_win32_rect){-1024,0,0,768};info->rcWork=(lib_win32_rect){0,0,600,500};return LIB_WIN32_TRUE; }
static lib_win32_wchar title_text[KVM_WINDOW_TITLE_CAPACITY];
static lib_u32 title_calls;
static lib_win32_bool LIB_WIN32_WINAPI capture_title(lib_win32_hwnd w,lib_win32_lpcwstr text)
{
    (void)w; ++title_calls;
    lib_size i=0u;
    do { title_text[i]=text[i]; } while(text[i++]!=0u && i<KVM_WINDOW_TITLE_CAPACITY);
    if(reenter_title) title_notification();
    return title_ok;
}
#undef lib_win32_get_capture
#undef lib_win32_set_capture
#undef lib_win32_release_capture
#undef lib_win32_set_focus
#undef lib_win32_set_foreground_window
#undef lib_win32_get_focus
#undef lib_win32_clip_cursor
#undef lib_win32_get_client_rect
#undef lib_win32_client_to_screen
#undef lib_win32_set_cursor
#undef lib_win32_set_window_long_ptr_a
#define lib_win32_set_window_long_ptr_a change_style
#undef lib_win32_get_window_placement
#define lib_win32_get_window_placement save_placement
#undef lib_win32_set_window_placement
#define lib_win32_set_window_placement restore_placement
#undef lib_win32_get_window_long_ptr_a
#undef lib_win32_set_window_pos
#undef lib_win32_set_window_text_w
#define lib_win32_get_capture get_capture
#define lib_win32_set_capture set_capture
#define lib_win32_release_capture release_capture
#define lib_win32_set_focus set_focus
#define lib_win32_set_foreground_window foreground
#define lib_win32_get_focus get_focus
#define lib_win32_clip_cursor clip
#undef lib_win32_get_clip_cursor
#define lib_win32_get_clip_cursor get_clip
#define lib_win32_get_client_rect get_client
#define lib_win32_client_to_screen to_screen
#define lib_win32_set_cursor cursor
#define lib_win32_get_window_long_ptr_a get_context
#define lib_win32_set_window_pos resize
#undef lib_win32_def_window_proc_w
#define lib_win32_def_window_proc_w default_message
#undef lib_win32_is_zoomed
#define lib_win32_is_zoomed is_zoomed
#undef lib_win32_is_iconic
#define lib_win32_is_iconic is_iconic
#undef lib_win32_get_proc_address
#define lib_win32_get_proc_address get_proc
#undef lib_win32_show_window
#define lib_win32_show_window show_window
#undef lib_win32_get_window_rect
#define lib_win32_get_window_rect get_outer
#undef lib_win32_adjust_window_rect_ex
#define lib_win32_adjust_window_rect_ex adjust_outer
#undef lib_win32_monitor_from_window
#define lib_win32_monitor_from_window monitor_for_window
#undef lib_win32_get_monitor_info_a
#define lib_win32_get_monitor_info_a get_monitor
#define lib_win32_set_window_text_w capture_title
#undef lib_win32_get_tick_count
#define lib_win32_get_tick_count clock_tick
#undef lib_win32_set_timer
#undef lib_win32_kill_timer
#define lib_win32_set_timer start_timer
#define lib_win32_kill_timer stop_timer
#undef lib_win32_invalidate_rect
#define lib_win32_invalidate_rect invalidate
#undef lib_win32_get_dc
#undef lib_win32_create_compatible_dc
#undef lib_win32_create_dibsection
#undef lib_win32_release_dc
#undef lib_win32_select_object
#undef lib_win32_delete_object
#undef lib_win32_delete_dc
#define lib_win32_get_dc surface_dc
#define lib_win32_create_compatible_dc compatible_dc
#define lib_win32_create_dibsection bitmap
#define lib_win32_release_dc release_dc
#define lib_win32_select_object select_bitmap
#define lib_win32_delete_object delete_bitmap
#define lib_win32_delete_dc delete_dc
#undef lib_win32_destroy_cursor
#define lib_win32_destroy_cursor delete_cursor
#undef lib_win32_register_raw_input_devices
#undef lib_win32_get_raw_input_data
#define lib_win32_register_raw_input_devices register_raw
#define lib_win32_get_raw_input_data read_raw
#undef lib_win32_get_registered_raw_input_devices
#define lib_win32_get_registered_raw_input_devices query_raw
#undef lib_win32_get_system_metrics
#define lib_win32_get_system_metrics metrics
#undef lib_win32_pat_blt
#define lib_win32_pat_blt paint_margin
#undef lib_win32_stretch_blt
#define lib_win32_stretch_blt paint_body
#undef lib_win32_invert_rect
#define lib_win32_invert_rect paint_cursor
#undef lib_win32_acquire_srwlock_exclusive
#undef lib_win32_release_srwlock_exclusive
#define lib_win32_acquire_srwlock_exclusive registration_lock
#define lib_win32_release_srwlock_exclusive registration_unlock
#include "kvm/window/win32/mouse.c"
#include "kvm/window/win32/geometry.c"
#include "kvm/window/win32/presentation.c"
#include "kvm/window/win32/component.c"

static void notify_loss(void) { win32_window_proc((lib_win32_hwnd)1,LIB_WIN32_WM_CAPTURECHANGED,0,0); }
static lib_bool notify_during_size;
static void size_notification(void)
{
    win32_window_proc((lib_win32_hwnd)1,LIB_WIN32_WM_SIZE,0,0);
    if (notify_during_size) {
        notify_during_size = LIB_FALSE;
        lib_test_assert(((kvm_win32_window_context *)context)->consuming);
        win32_window_proc((lib_win32_hwnd)1,WIN32_WINDOW_MAILBOX_READY,0,0);
    }
}
static void user_size_notification(void)
{
    lib_win32_rect outer = {0,0,client.right+16,client.bottom+39};
    win32_window_proc((lib_win32_hwnd)1,LIB_WIN32_WM_ENTERSIZEMOVE,0,0);
    win32_window_proc((lib_win32_hwnd)1,LIB_WIN32_WM_SIZING,LIB_WIN32_WMSZ_BOTTOMRIGHT,(lib_win32_lparam)&outer);
    size_notification();
    win32_window_proc((lib_win32_hwnd)1,LIB_WIN32_WM_EXITSIZEMOVE,0,0);
}
static void resize_frame(lib_win32_hwnd w, kvm_win32_window_context *c,
    lib_u32 width, lib_u32 height)
{
    c->window=w;
    c->surface.width=width; c->surface.height=height;
    kvm_window_resize_client(&c->logic,LIB_TRUE);
}

static void check_frame_scale(lib_win32_hwnd w, kvm_win32_window_context *c)
{
    lib_win32_minmaxinfo limits = {0};
    lib_win32_rect outer = {0,0,1616,1239};
    resize_frame(w,c,1280,960);
    lib_test_assert(sized.right==600 && sized.bottom==477);
    limits.ptMinTrackSize=(lib_win32_point){100,100};
    limits.ptMaxTrackSize=(lib_win32_point){600,500};
    limits.ptMaxSize=(lib_win32_point){600,500};
    win32_window_proc(w,LIB_WIN32_WM_GETMINMAXINFO,0,(lib_win32_lparam)&limits);
    lib_test_assert(limits.ptMaxTrackSize.x==LIB_INT32_MAX &&
        limits.ptMaxTrackSize.y==LIB_INT32_MAX);
    lib_test_assert(limits.ptMinTrackSize.x==100 && limits.ptMaxSize.x==600);
    win32_window_proc(w,LIB_WIN32_WM_SIZING,LIB_WIN32_WMSZ_BOTTOMRIGHT,(lib_win32_lparam)&outer);
    lib_test_assert(outer.right==1616 && outer.bottom==1239);
    win32_window_proc(w,LIB_WIN32_WM_NCLBUTTONDBLCLK,LIB_WIN32_HTCAPTION,0);
    lib_test_assert(sized.right==1296 && sized.bottom==999);
    /* Frame changes preserve natural scale, including a different aspect. */
    resize_frame(w,c,640,400);
    lib_test_assert(client.right==640 && client.bottom==400);
    resize_frame(w,c,1280,960);
    lib_test_assert(client.right==1280 && client.bottom==960);
    win32_window_proc(w,LIB_WIN32_WM_SYSCOMMAND,LIB_WIN32_SC_MAXIMIZE,0);
    lib_test_assert(sized.right==600 && sized.bottom==477);
    lib_u32 scale_pixels=c->logic.scale_pixels, scale_source=c->logic.scale_source;
    for (lib_u32 i=0;i<10u;++i) {
        resize_frame(w,c,640,400);
        lib_test_assert(client.right==292 && client.bottom==183);
        resize_frame(w,c,1280,960);
        lib_test_assert(client.right==584 && client.bottom==438);
        lib_test_assert(c->logic.scale_pixels==scale_pixels && c->logic.scale_source==scale_source);
    }
}

static void check_user_scale(lib_win32_hwnd w, kvm_win32_window_context *c)
{
    /* A user resize, not a frame transition, chooses the next scale. */
    client=(lib_win32_rect){0,0,1600,1200};
    user_size_notification();
    resize_frame(w,c,640,400);
    lib_test_assert(client.right==800 && client.bottom==500);
    for (lib_win32_wparam edge=LIB_WIN32_WMSZ_LEFT; edge<=LIB_WIN32_WMSZ_BOTTOMRIGHT; ++edge) {
        lib_win32_rect drag = {0,0,816,539};
        win32_window_proc(w,LIB_WIN32_WM_ENTERSIZEMOVE,0,0);
        lib_test_assert(win32_window_proc(w,LIB_WIN32_WM_SIZING,edge,(lib_win32_lparam)&drag)==LIB_WIN32_TRUE);
        size_notification();
        win32_window_proc(w,LIB_WIN32_WM_EXITSIZEMOVE,0,0);
        lib_test_assert(!c->geometry.sizing && c->logic.scale_pixels==800 && c->logic.scale_source==640);
    }
    c->surface.width=320; c->surface.height=240;
    win32_window_proc(w,LIB_WIN32_WM_NCLBUTTONDBLCLK,LIB_WIN32_HTCAPTION,0);
    lib_test_assert(sized.right==336 && sized.bottom==279);
}

static void check_resize_policy(lib_win32_hwnd w, kvm_win32_window_context *c)
{
    /* Reproduce snap -> drag restore: native direction 9 is not an edge. */
    c->surface.width=640; c->surface.height=400;
    kvm_window_resize_client(&c->logic,LIB_FALSE);
    client=(lib_win32_rect){0,0,320,536};
    user_size_notification();
    lib_test_assert(client.right==320 && client.bottom==200 && c->logic.scale_pixels==320);
    lib_win32_rect outer=(lib_win32_rect){-8,-8,648,431};
    lib_win32_rect preserved=outer;
    lib_u32 defaults=default_messages;
    c->logic.component->content_policy=KVM_WINDOW_CONTENT_ADAPTIVE;
    win32_window_proc(w,LIB_WIN32_WM_NCLBUTTONDBLCLK,LIB_WIN32_HTCAPTION,0);
    lib_test_assert(default_messages==defaults+1u);
    win32_window_proc(w,LIB_WIN32_WM_SYSCOMMAND,LIB_WIN32_SC_MAXIMIZE,0);
    lib_test_assert(default_messages==defaults+2u);
    win32_window_proc(w,LIB_WIN32_WM_SIZING,LIB_WIN32_WMSZ_BOTTOMRIGHT,(lib_win32_lparam)&outer);
    lib_test_assert(default_messages==defaults+3u && !c->geometry.sizing &&
        lib_memory_compare(&outer,&preserved,sizeof(outer))==0);
    defaults=default_messages;
    c->logic.component->content_policy=KVM_WINDOW_CONTENT_SCALE;
    win32_window_proc(w,LIB_WIN32_WM_SIZING,9,(lib_win32_lparam)&outer);
    lib_test_assert(default_messages==defaults+1u &&
        outer.left==preserved.left && outer.top==preserved.top &&
        outer.right==preserved.right && outer.bottom==preserved.bottom);
    client=(lib_win32_rect){0,0,640,100};
    user_size_notification();
    lib_test_assert(client.right==640 && client.bottom==400 && c->logic.scale_pixels==640);
    /* Width wins even when the resulting height extends beyond the desktop. */
    client=(lib_win32_rect){0,0,1280,100};
    user_size_notification();
    lib_test_assert(client.right==1280 && client.bottom==800 && c->logic.scale_pixels==1280);
    resize_frame(w,c,320,240);
    lib_test_assert(client.right==640 && client.bottom==480);
    lib_u32 scale_pixels=c->logic.scale_pixels, scale_source=c->logic.scale_source;
    client=(lib_win32_rect){0,0,0,0};
    size_notification();
    lib_test_assert(c->logic.scale_pixels==scale_pixels && c->logic.scale_source==scale_source);
    /* Actual native failure and unrepresentable dimensions remain failures. */
    client=(lib_win32_rect){0,0,640,100};
    resize_ok=LIB_FALSE;
    lib_test_assert(kvm_window_enforce_aspect(&c->logic,640,400,KVM_WINDOW_SNAP_NONE)==LIB_STATUS_IO_ERROR);
    resize_ok=LIB_TRUE;
    lib_test_assert(kvm_window_enforce_aspect(&c->logic,1,LIB_UINT32_MAX,KVM_WINDOW_SNAP_NONE)==LIB_STATUS_IO_ERROR);
}

/* Native regions fit both axes. Restoring from the top keeps width,
   restoring from either side keeps height, without desktop limits. */
static void check_native_snap(lib_win32_hwnd w, kvm_win32_window_context *c)
{
    static const struct snap_case {
        kvm_window_snap axis;
        lib_win32_point region, fit, resized, restored, next;
    } cases[] = {
        {KVM_WINDOW_SNAP_TOP,  {1200,200}, {320,200}, {160,120}, {1280,960}, {2560,1600}},
        {KVM_WINDOW_SNAP_SIDE, {240,600},  {240,150}, {120,90},  {1200,900}, {2400,1500}}
    };
    for (lib_size i=0; i<sizeof(cases)/sizeof(*cases); ++i) {
        const struct snap_case *snap=&cases[i];
        lib_u32 scale_pixels=c->logic.scale_pixels, scale_source=c->logic.scale_source;
        native_zoomed=snap->axis==KVM_WINDOW_SNAP_TOP;
        native_arranged=snap->axis==KVM_WINDOW_SNAP_SIDE;
        client=(lib_win32_rect){0,0,snap->region.x,snap->region.y};
        size_notification();
        lib_test_assert(client.right==snap->fit.x);
        lib_test_assert(client.bottom==snap->fit.y);
        lib_test_assert(c->logic.layout.snap==snap->axis);
        /* Frame-driven native reentry does not consume the saved snap axis. */
        c->logic.layout.client_surface_width=640;
        resize_frame(w,c,320,240);
        lib_test_assert(c->logic.layout.snap==snap->axis);
        lib_test_assert(client.right==snap->resized.x && client.bottom==snap->resized.y);
        lib_test_assert(c->logic.scale_pixels==scale_pixels && c->logic.scale_source==scale_source);
        native_zoomed=native_arranged=LIB_FALSE;
        client=(lib_win32_rect){0,0,1280,900};
        size_notification();
        lib_test_assert(client.right==snap->restored.x);
        lib_test_assert(client.bottom==snap->restored.y);
        lib_test_assert(c->logic.layout.snap==KVM_WINDOW_SNAP_NONE);
        resize_frame(w,c,640,400);
        lib_test_assert(client.right==snap->next.x);
        lib_test_assert(client.bottom==snap->next.y);
    }
}

static void check_sizing_policy(void)
{
    lib_win32_rect saved_client=client;
    static kvm_window owner_window;
    kvm_win32_window_context c = { .logic.component = &owner_window };
    lib_win32_hwnd w = (lib_win32_hwnd)1;
    c.window = w;
    context = &c;
    sizing_messages=LIB_TRUE;
    win32_window_proc(w,LIB_WIN32_WM_NCLBUTTONDBLCLK,LIB_WIN32_HTCAPTION,0);
    lib_test_assert(client.right == saved_client.right && client.bottom == saved_client.bottom);
    /* A native minimum must not become a 15x scale for later frames. */
    minimum_client_width=120;
    resize_frame(w,&c,8,1);
    lib_test_assert(client.right==120 && c.logic.scale_pixels==8 && c.logic.scale_source==8);
    /* Showing the window can repeat WM_SIZE without changing its client. */
    size_notification();
    lib_test_assert(c.logic.scale_pixels==8 && c.logic.scale_source==8);
    resize_frame(w,&c,640,400);
    lib_test_assert(client.right==640 && client.bottom==400);
    client=(lib_win32_rect){0,0,800,500};
    size_notification();
    lib_test_assert(c.logic.scale_pixels==8 && c.logic.scale_source==8);
    minimum_client_width=0;
    c=(kvm_win32_window_context){.logic.component=&owner_window};
    check_frame_scale(w,&c);
    check_user_scale(w,&c);
    check_resize_policy(w,&c);
    c.surface.width=640; c.surface.height=400;
    check_native_snap(w,&c);
    /* Minimize must not consume a pending side restore; explicit natural and
       maximize commands do clear it, without becoming a top-snap state. */
    c.logic.layout.snap=KVM_WINDOW_SNAP_SIDE; native_minimized=LIB_TRUE;
    client=(lib_win32_rect){0,0,0,0}; size_notification();
    lib_test_assert(c.logic.layout.snap==KVM_WINDOW_SNAP_SIDE);
    native_minimized=LIB_FALSE; native_zoomed=LIB_TRUE;
    win32_window_proc(w,LIB_WIN32_WM_NCLBUTTONDBLCLK,LIB_WIN32_HTCAPTION,0);
    lib_test_assert(c.logic.layout.snap==KVM_WINDOW_SNAP_NONE && client.right==640 && client.bottom==400);
    native_zoomed=LIB_TRUE; c.logic.layout.snap=KVM_WINDOW_SNAP_TOP;
    win32_window_proc(w,LIB_WIN32_WM_SYSCOMMAND,LIB_WIN32_SC_MAXIMIZE,0);
    lib_test_assert(c.logic.layout.snap==KVM_WINDOW_SNAP_NONE && client.right==584 && client.bottom==365);
    native_arranged=LIB_TRUE; c.logic.layout.snap=KVM_WINDOW_SNAP_SIDE;
    win32_window_proc(w,LIB_WIN32_WM_NCLBUTTONDBLCLK,LIB_WIN32_HTCAPTION,0);
    lib_test_assert(!native_arranged && c.logic.layout.snap==KVM_WINDOW_SNAP_NONE && client.right==640 && client.bottom==400);
    arranged_available=LIB_FALSE; native_arranged=LIB_TRUE;
    lib_test_assert(kvm_win32_snap_state(w)==KVM_WINDOW_SNAP_NONE);
    arranged_available=LIB_TRUE; native_arranged=LIB_FALSE;
    context=LIB_NULL;
    sizing_messages=LIB_FALSE;
    client=saved_client;
}
static void check_adaptive_drag(void)
{
    static kvm_window window = { .content_policy = KVM_WINDOW_CONTENT_ADAPTIVE };
    lib_win32_hwnd w = (lib_win32_hwnd)1;
    kvm_win32_window_context c = { .logic.component=&window, .window=w, .logic.mode.frozen=LIB_TRUE,
        .surface.width=8, .surface.height=16 };
    const lib_win32_rect saved = client;
    const lib_win32_point start = origin;
    const struct { lib_win32_wparam edge; lib_i32 left, top, dw, dh; } cases[] = {
        {LIB_WIN32_WMSZ_LEFT, 6,0,-6,0}, {LIB_WIN32_WMSZ_RIGHT, 0,0,-6,0},
        {LIB_WIN32_WMSZ_TOP, 0,6,0,-6}, {LIB_WIN32_WMSZ_BOTTOM, 0,0,0,-6},
        {LIB_WIN32_WMSZ_TOPLEFT, -6,-6,6,6}, {LIB_WIN32_WMSZ_TOPRIGHT, 0,6,6,-6},
        {LIB_WIN32_WMSZ_BOTTOMLEFT, 6,0,-6,6}, {LIB_WIN32_WMSZ_BOTTOMRIGHT, 0,0,6,6}
    };
    context = &c;
    for (lib_size i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        origin = start;
        client = (lib_win32_rect){0,0,12,20};
        size_notification();
        win32_window_proc(w, LIB_WIN32_WM_ENTERSIZEMOVE, 0, 0);
        win32_window_proc(w, LIB_WIN32_WM_SIZING, cases[i].edge, (lib_win32_lparam)&client);
        origin.x += cases[i].left;
        origin.y += cases[i].top;
        client.right += cases[i].dw;
        client.bottom += cases[i].dh;
        size_notification();
        win32_window_proc(w, LIB_WIN32_WM_SIZING, cases[i].edge, (lib_win32_lparam)&client);
        kvm_window_rect display;
        lib_test_assert(kvm_window_display_rect(&c.logic, &display));
        lib_test_assert(display.left + origin.x == start.x + 2);
        lib_test_assert(display.top + origin.y == start.y + 2);
        lib_test_assert(display.right - display.left == 8 && display.bottom - display.top == 16);
        lib_u32 before = full_invalidations;
        win32_window_proc(w, LIB_WIN32_WM_EXITSIZEMOVE, 0, 0);
        lib_test_assert(full_invalidations == before + 1u);
        lib_test_assert(kvm_window_display_rect(&c.logic, &display));
        lib_test_assert(display.left == (cases[i].dw < 0 ? 0 : 2 + cases[i].dw / 2));
        lib_test_assert(display.top == (cases[i].dh < 0 ? 0 : 2 + cases[i].dh / 2));
    }
    win32_window_proc(w, LIB_WIN32_WM_ENTERSIZEMOVE, 0, 0);
    origin.x += 50;
    win32_window_proc(w, LIB_WIN32_WM_MOVE, 0, 0);
    kvm_window_rect display;
    lib_test_assert(kvm_window_display_rect(&c.logic, &display) && display.left == 5);
    win32_window_proc(w, LIB_WIN32_WM_EXITSIZEMOVE, 0, 0);
    origin = start;
    client = saved;
    context = LIB_NULL;
}

static void check_split_paint(void)
{
    static kvm_window_frame_storage frame;
    lib_test_assert(kvm_window_frame_prepare_text(&frame, 1u, 1u, 1u, LIB_TRUE) == LIB_STATUS_OK);
    kvm_text_frame *text = frame.data.text;
    text->text_columns = text->text_rows = 1u;
    text->cursor_mode = KVM_CURSOR_SOURCE;
    text->cursor_phase = LIB_TRUE;
    text->cursor[0] = (kvm_text_cursor_span){0u, 2u};
    text->cursor[1] = (kvm_text_cursor_span){12u, 4u};
    static kvm_window owner_window;
    kvm_win32_window_context c = {.logic.component = &owner_window, .logic.frame = &frame.frame, .surface.dc = (lib_win32_hdc)1,
        .surface.width = 8u, .surface.height = 16u, .geometry.client_width = 8, .geometry.client_height = 16};
    for (lib_u32 step = 0; step < 3u; ++step) {
        if (step == 1u) text->cursor[1].height = 0u;
        if (step == 2u) text->cursor_phase = LIB_FALSE;
        kvm_window_paint plan;
        lib_test_assert(kvm_window_prepare_paint(&c.logic, &plan) && plan.count == 2u - step);
        lib_test_assert(win32_window_paint(&c, (lib_win32_hdc)1));
        for (lib_u32 pixel = 0; pixel < 128u; ++pixel)
            lib_test_assert(painted[pixel] == (step < 2u && (pixel < 16u || (step == 0u && pixel >= 96u))));
    }
    owner_window.content_policy = KVM_WINDOW_CONTENT_ADAPTIVE;
    text->cursor_phase = LIB_TRUE;
    const lib_i32 sizes[][5] = {
        {8,16,0,0,0}, {6,12,0,0,0}, {11,12,1,0,2}, {6,20,0,2,2}, {11,20,1,2,4}
    };
    for (lib_size i = 0; i < sizeof(sizes) / sizeof(sizes[0]); ++i) {
        c.geometry.client_width = sizes[i][0];
        c.geometry.client_height = sizes[i][1];
        paint_x = sizes[i][2];
        paint_y = sizes[i][3];
        margins = 0;
        lib_test_assert(win32_window_paint(&c, (lib_win32_hdc)1));
        lib_test_assert(margins == (lib_u32)sizes[i][4]);
        lib_test_assert(painted[15] && !painted[16]);
    }
    fail_margin = LIB_TRUE;
    lib_test_assert(!win32_window_paint(&c, (lib_win32_hdc)1));
    kvm_window_frame_release(&frame);
}
static void check_callback_contention(void)
{
    if (contend_on_callback) {
        kvm_win32_mouse competitor = {0};
        lib_u32 before = clips;
        lib_test_assert(!registration_locked);
        lib_test_assert(kvm_win32_mouse_capture(&competitor, (lib_win32_hwnd)2) == LIB_STATUS_INVALID_STATE);
        lib_test_assert(!competitor.captured && clips == before && raw_binding.hwndTarget == (lib_win32_hwnd)1);
    }
}
static lib_status immediate_notification(void *p)
{ (void)p; win32_window_proc((lib_win32_hwnd)1,WIN32_WINDOW_MAILBOX_READY,0,0); return 0; }
typedef struct ack_probe {
    const kvm_win32_window_context *window;
    lib_u32 count, pixel;
    lib_bool frozen, captured;
} ack_probe;

static void title_notification(void)
{
    kvm_win32_window_context *c=context;
    reenter_title=0;
    const ack_probe *ack = c->logic.component->base.input_context;
    lib_test_assert(c->consuming && c->logic.mode.frozen);
    lib_test_assert(kvm_window_request_ack(c->logic.component)==LIB_STATUS_OK);
    lib_test_assert(!ack->count);
    lib_test_assert(kvm_window_set_frozen(c->logic.component, LIB_FALSE)==0);
    lib_test_assert(c->logic.mode.frozen); /* Nested notification must not drain ahead of this control. */
}
static lib_i32 mouse_dx, mouse_dy;
static kvm_input_event last_mouse, previous_mouse;
static lib_bool input(void *p,const kvm_input_event *e)
{
    if (e->type == KVM_EVENT_WINDOW_VIEWPORT_CHANGED) {
        const kvm_win32_window_context *c = ((ack_probe *)p)->window;
        lib_test_assert(e->source_identity == c->logic.component->base.source_identity);
        lib_test_assert(!c->logic.mode.frozen && kvm_window_adaptive(c->logic.component, c->logic.mode) && c->logic.component->viewport_pending);
        return !reject_input;
    }
    if (e->type == KVM_EVENT_ACK) {
        ack_probe *ack = p;
        const kvm_win32_window_context *c = ack->window;
        lib_test_assert(e->source_identity == c->logic.component->base.source_identity);
        ++ack->count;
        ack->frozen = c->logic.mode.frozen;
        ack->captured = c->mouse.captured;
        ack->pixel = surface_bits[0];
        return !reject_input;
    }
    if (e->type == KVM_EVENT_INPUT_RESET) { ++input_resets; return !reject_input; }
    lib_test_assert(e->type == KVM_EVENT_MOUSE);
    previous_mouse = last_mouse;
    last_mouse = *e;
    mouse_dx = e->data.mouse.delta_x;
    mouse_dy = e->data.mouse.delta_y;
    ++events;
    return !reject_input;
}
static void failure(void *p,lib_u64 id,lib_status status)
{ (void)p;(void)id;(void)status; }
static lib_status join(kvm_component *p)
{ (void)p; return LIB_STATUS_OK; }
static void dispose(kvm_component *p) { kvm_component_mailboxes_destroy(&p->mailboxes); }
static lib_u32 control_failures;
static void invalid_control_failure(void *p, lib_u64 id, lib_status status)
{ (void)p; lib_test_assert(id && status==LIB_STATUS_INVALID_ARGUMENT); ++control_failures; }
static void check_unknown_control(void)
{
    static kvm_window window;
    static kvm_win32_window_context c;
    kvm_component_options options={.input_sink=input,.failure_sink=invalid_control_failure};
    kvm_component_control command={.kind=LIB_UINT32_MAX};
    lib_test_assert(kvm_component_initialize(&window.base, &options, join, dispose)==0);
    lib_test_assert(kvm_component_mailboxes_select_notify(&window.base.mailboxes,LIB_NULL,LIB_NULL)==0);
    c.window=(lib_win32_hwnd)1;
    c.logic.component=&window;
    lib_test_assert(kvm_component_enqueue_control(&window.base,&command)==0);
    lib_test_assert(!kvm_window_consume_mailboxes(&c.logic));
    lib_test_assert(window.base.stopping && window.base.mailboxes.closed);
    lib_test_assert(control_failures==1);
    lib_test_assert(kvm_component_destroy(&window.base)==0);
}
static void check_freeze_ack(kvm_win32_window_context *c)
{
    ack_probe *ack = c->logic.component->base.input_context;
    focus_requests=foreground_requests=0;
    lib_test_assert(kvm_window_set_frozen(c->logic.component, LIB_FALSE)==LIB_STATUS_OK);
    lib_test_assert(kvm_window_consume_mailboxes(&c->logic));
    lib_test_assert(focus_requests==0 && foreground_requests==0);
    clip_ok=1;
    lib_test_assert(kvm_win32_mouse_capture(&c->mouse,(lib_win32_hwnd)1)==LIB_STATUS_OK);
    focus_requests=foreground_requests=0;
    lib_u32 releases_before_freeze=releases;
    lib_test_assert(kvm_window_set_frozen(c->logic.component, LIB_TRUE)==LIB_STATUS_OK);
    lib_test_assert(kvm_window_request_ack(c->logic.component)==LIB_STATUS_OK);
    lib_test_assert(c->mouse.captured && !c->logic.mode.frozen);
    lib_test_assert(!ack->count);
    lib_test_assert(kvm_window_consume_mailboxes(&c->logic));
    lib_test_assert(c->logic.mode.frozen && !c->mouse.captured && releases==releases_before_freeze+1);
    lib_test_assert(ack->count==1);
    lib_test_assert(ack->frozen);
    lib_test_assert(!ack->captured);
    ack->count=0;
    lib_test_assert(kvm_window_set_frozen(c->logic.component, LIB_TRUE)==LIB_STATUS_OK);
    lib_test_assert(kvm_window_request_ack(c->logic.component)==LIB_STATUS_OK);
    lib_test_assert(focus_requests==0 && foreground_requests==0);
    lib_test_assert(kvm_window_set_frozen(c->logic.component, LIB_FALSE)==LIB_STATUS_OK);
    lib_test_assert(kvm_window_consume_mailboxes(&c->logic));
    lib_test_assert(focus_requests==1 && foreground_requests==1 && !c->mouse.captured);
    lib_test_assert(ack->count==1);
    lib_test_assert(ack->frozen);
    lib_test_assert(!c->logic.mode.frozen);
    ack->count=0;
    lib_test_assert(kvm_window_request_ack(c->logic.component)==LIB_STATUS_OK);
    lib_test_assert(kvm_window_request_ack(c->logic.component)==LIB_STATUS_OK);
    lib_test_assert(kvm_window_consume_mailboxes(&c->logic));
    lib_test_assert(ack->count==2);
    lib_test_assert(!ack->frozen);
}

static void init_window_probe(kvm_window *window, kvm_win32_window_context *c,
    ack_probe *ack, kvm_mailbox_notify_fn notify)
{
    kvm_component_options options={.input_sink=input,.input_context=ack,.failure_sink=failure};
    *ack=(ack_probe){.window=c};
    c->window=(lib_win32_hwnd)1; c->logic.component=window;
    lib_test_assert(kvm_component_initialize(&window->base,&options,join,dispose)==LIB_STATUS_OK);
    lib_test_assert(kvm_component_mailboxes_select_notify(&window->base.mailboxes,
        notify,c)==LIB_STATUS_OK);
}

static void check_fullscreen(kvm_window_content_policy policy, lib_bool frozen)
{
    static kvm_window window;
    kvm_win32_window_context c = { .window = (lib_win32_hwnd)1, .logic.mode.frozen = frozen,
        .transparent_cursor = (lib_win32_hcursor)5, .surface.width = 320, .surface.height = 200,
        .logic.layout = { .client_surface_width = 320, .client_surface_height = 200 },
        .logic.scale_pixels = 640, .logic.scale_source = 320 };
    ack_probe ack;
    kvm_window_rect display;
    const lib_win32_rect saved = client;
    context = &c;
    window.content_policy = policy;
    init_window_probe(&window, &c, &ack, LIB_NULL);
    client = (lib_win32_rect){ 0, 0, 640, 400 };
    lib_test_assert(kvm_window_set_fullscreen(&window, LIB_TRUE) == LIB_STATUS_OK && !c.logic.mode.fullscreen);
    lib_test_assert(kvm_window_consume_mailboxes(&c.logic));
    lib_test_assert(c.mouse.captured == !frozen);
    lib_test_assert(kvm_window_set_frozen(&window, LIB_TRUE) == LIB_STATUS_OK);
    lib_test_assert(kvm_window_consume_mailboxes(&c.logic));
    lib_test_assert(!c.mouse.captured && owner == LIB_NULL);
    lib_test_assert(kvm_window_set_frozen(&window, LIB_FALSE) == LIB_STATUS_OK);
    lib_test_assert(kvm_window_request_ack(&window) == LIB_STATUS_OK);
    lib_test_assert(kvm_window_consume_mailboxes(&c.logic));
    lib_test_assert(ack.captured && !ack.frozen);
    lib_test_assert(owner == c.window && selected_cursor == c.transparent_cursor);
    lib_test_assert(clipped.right - clipped.left == client.right - client.left &&
        clipped.bottom - clipped.top == client.bottom - client.top);
    lib_test_assert(kvm_window_release_mouse(&window) == LIB_STATUS_OK);
    lib_test_assert(kvm_window_set_frozen(&window, LIB_FALSE) == LIB_STATUS_OK);
    lib_test_assert(kvm_window_set_fullscreen(&window, LIB_TRUE) == LIB_STATUS_OK);
    lib_test_assert(kvm_window_consume_mailboxes(&c.logic));
    lib_test_assert(!c.mouse.captured && owner == LIB_NULL);
    lib_test_assert(c.logic.mode.fullscreen && window.content_policy == policy);
    lib_test_assert((fullscreen_style & LIB_WIN32_WS_OVERLAPPEDWINDOW) == 0);
    lib_test_assert(kvm_window_display_rect(&c.logic, &display));
    lib_test_assert(display.left == 352 && display.top == 284 && display.right == 672);
    lib_test_assert(kvm_window_set_fullscreen(&window, LIB_FALSE) == LIB_STATUS_OK);
    lib_test_assert(kvm_window_consume_mailboxes(&c.logic));
    lib_test_assert(!c.logic.mode.fullscreen && window.content_policy == policy);
    lib_test_assert(kvm_window_set_frozen(&window, LIB_TRUE) == LIB_STATUS_OK);
    lib_test_assert(kvm_window_set_frozen(&window, LIB_FALSE) == LIB_STATUS_OK);
    lib_test_assert(kvm_window_consume_mailboxes(&c.logic));
    lib_test_assert(!c.mouse.captured && owner == LIB_NULL);
    lib_test_assert((fullscreen_style & LIB_WIN32_WS_OVERLAPPEDWINDOW) == LIB_WIN32_WS_OVERLAPPEDWINDOW);
    lib_test_assert(kvm_window_display_rect(&c.logic, &display));
    lib_test_assert(display.left == (policy == KVM_WINDOW_CONTENT_SCALE ? 0 : 160));
    lib_test_assert(c.logic.scale_pixels == 640 && c.logic.scale_source == 320);
    resize_ok = 0;
    lib_test_assert(kvm_window_set_fullscreen(&window, LIB_TRUE) == LIB_STATUS_OK);
    lib_test_assert(!kvm_window_consume_mailboxes(&c.logic));
    lib_test_assert(window.base.failure == LIB_STATUS_IO_ERROR && !c.mouse.captured);
    lib_test_assert(!c.logic.mode.fullscreen && window.content_policy == policy);
    resize_ok = 1;
    lib_test_assert(kvm_component_destroy(&window.base) == LIB_STATUS_OK);
    context = LIB_NULL;
    client = saved;
}

static void check_ack_dispatch(void)
{
    static kvm_window window;
    static kvm_win32_window_context c;
    ack_probe ack;
    context=&c;
    init_window_probe(&window,&c,&ack,LIB_NULL);
    title_ok=0;
    lib_test_assert(kvm_window_set_title(&window,"rejected")==LIB_STATUS_OK);
    lib_test_assert(kvm_window_request_ack(&window)==LIB_STATUS_OK);
    lib_test_assert(!kvm_window_consume_mailboxes(&c.logic));
    lib_test_assert(window.base.stopping);
    lib_test_assert(!ack.count);
    lib_test_assert(kvm_component_destroy(&window.base) == LIB_STATUS_OK);
    init_window_probe(&window,&c,&ack,immediate_notification);
    c.logic.mode.frozen=1; title_ok=1; reenter_title=1;
    lib_test_assert(kvm_component_mailboxes_select_notify(&window.base.mailboxes,
        immediate_notification,&c) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(!window.base.mailboxes.wake);
    lib_test_assert(kvm_window_set_title(&window,"reentrant notification")==0);
    lib_test_assert(!c.logic.mode.frozen);
    lib_test_assert(!c.consuming);
    lib_test_assert(!window.base.mailboxes.control_count);
    lib_test_assert(ack.count==1);
    lib_test_assert(ack.frozen);
    lib_test_assert(kvm_component_destroy(&window.base) == LIB_STATUS_OK);

    /* Sink rejection must stop the FIFO before the next control executes. */
    init_window_probe(&window,&c,&ack,LIB_NULL);
    reject_input=1;
    lib_test_assert(kvm_window_request_ack(&window)==LIB_STATUS_OK);
    lib_test_assert(kvm_window_set_frozen(&window, LIB_TRUE)==LIB_STATUS_OK);
    lib_test_assert(!kvm_window_consume_mailboxes(&c.logic));
    lib_test_assert(ack.count==1);
    lib_test_assert(window.base.failure==LIB_STATUS_IO_ERROR);
    lib_test_assert(window.base.mailboxes.control_count==1);
    lib_test_assert(!c.logic.mode.frozen);
    reject_input=0;
    lib_test_assert(kvm_component_destroy(&window.base)==0);
    context=LIB_NULL;
}

static void present_frame(kvm_win32_window_context *c, const kvm_window_frame *frame)
{
    lib_test_assert(test_window_frame(c->logic.component,frames,frame)==LIB_STATUS_OK);
    kvm_window_consume_frame(&c->logic);
}

static lib_bool damage_is(lib_i32 left, lib_i32 top, lib_i32 right, lib_i32 bottom)
{
    return invalidated.left == left && invalidated.top == top &&
        invalidated.right == right && invalidated.bottom == bottom;
}

static void check_cursor_damage(kvm_win32_window_context *c,
    kvm_window_frame_storage *frame)
{
    /* Same black bitmap, but a new cursor overlay must still invalidate. */
    kvm_window_frame_release(frame);
    lib_test_assert(kvm_window_frame_prepare_text(frame, 1u, 2u, 1u, LIB_TRUE) == LIB_STATUS_OK);
    frame->data.text->font_height=4;
    frame->data.text->cursor_mode=KVM_CURSOR_HOST;
    frame->data.text->cursor[0]=(kvm_text_cursor_span){3u,1u};
    c->logic.cursor_blink_visible=1;
    lib_u32 before=invalidations;
    present_frame(c,&frame->frame);
    lib_test_assert(invalidations==before+1 && invalidated.top==3 && invalidated.bottom==4);
    frame->data.text->cursor_row=1;
    present_frame(c,&frame->frame);
    lib_test_assert(invalidations==before+3 && previous_invalidated.top==3 && previous_invalidated.bottom==4);
    lib_test_assert(invalidated.top==7 && invalidated.bottom==8);
    present_frame(c,&frame->frame);
    lib_test_assert(invalidations==before+3); /* Identical bitmap and cursor. */
    c->logic.cursor_blink_due=ticks+250;
    ticks+=250;
    kvm_window_advance_cursor_blink(&c->logic);
    lib_test_assert(!c->logic.cursor_blink_visible && invalidations==before+4 && invalidated.top==7);
    ticks+=250;
    kvm_window_advance_cursor_blink(&c->logic);
    lib_test_assert(c->logic.cursor_blink_visible && invalidations==before+5);
    /* Source phases redraw an unchanged bitmap and ignore every host tick. */
    frame->data.text->cursor_mode=KVM_CURSOR_SOURCE;
    frame->data.text->cursor_phase=LIB_TRUE;
    present_frame(c,&frame->frame);
    lib_test_assert(kvm_window_cursor_visible(&c->logic));
    lib_u32 source_before=invalidations;
    c->logic.cursor_blink_visible=LIB_FALSE;
    lib_win32_dword source_due=c->logic.cursor_blink_due;
    ticks+=1000;
    kvm_window_advance_cursor_blink(&c->logic);
    lib_test_assert(kvm_window_cursor_visible(&c->logic) &&
        c->logic.cursor_blink_due==source_due && invalidations==source_before);
    frame->data.text->cursor_phase=LIB_FALSE;
    present_frame(c,&frame->frame);
    lib_test_assert(!kvm_window_cursor_visible(&c->logic) && invalidations==source_before+1);
    frame->data.text->cursor_mode=KVM_CURSOR_HOST;
    present_frame(c,&frame->frame);
    lib_test_assert(kvm_window_cursor_visible(&c->logic) && c->logic.cursor_blink_due==ticks+250);
    /* HOST ignores the source's false phase and starts a fresh bright interval. */
    before=invalidations;
    frame->data.text->cursor_mode=KVM_CURSOR_DISABLED;
    present_frame(c,&frame->frame);
    lib_test_assert(invalidations==before+1 && invalidated.top==7);
}

static void check_surface_damage(void)
{
    static kvm_window window;
    static kvm_win32_window_context c;
    static kvm_window_frame_storage frame;
    ack_probe ack;
    init_window_probe(&window,&c,&ack,LIB_NULL);
    c.surface.dc=(lib_win32_hdc)2; c.surface.pixels=surface_bits;
    c.surface.width=c.surface.height=c.logic.layout.client_surface_width=c.logic.layout.client_surface_height=8;
    c.geometry.client_width=c.geometry.client_height=8;
    lib_test_assert(kvm_window_frame_prepare_graphics(&frame, 8u, 8u, 8u) == LIB_STATUS_OK);
    /* A reentrant resize invalidating surface geometry must not touch pixels. */
    lib_win32_rect saved_client=client;
    c.logic.layout.client_surface_width=0;
    surface_bits[0]=0x123456;
    context=&c;
    shrink_on_resize=&c.surface.width;
    sizing_messages=LIB_TRUE;
    present_frame(&c,&frame.frame);
    lib_test_assert(c.surface.width==1 && !c.surface.valid && surface_bits[0]==0x123456 && !c.logic.frame);
    shrink_on_resize=LIB_NULL;
    c.surface.width=8;
    c.logic.layout.client_surface_width=0;
    notify_during_size=LIB_TRUE;
    lib_test_assert(test_window_frame(&window, frames, &frame.frame)==LIB_STATUS_OK);
    lib_test_assert(kvm_window_request_ack(&window)==LIB_STATUS_OK);
    immediate_notification(LIB_NULL);
    lib_test_assert(!notify_during_size && !c.consuming && ack.count==1 && ack.pixel==0);
    ack.count=0;
    sizing_messages=LIB_FALSE;
    context=LIB_NULL;
    client=saved_client;
    lib_test_assert(c.surface.valid && invalidated.right==8 && invalidated.bottom==8);
    lib_u32 before=invalidations;
    /* Two updates before LIB_WIN32_WM_PAINT must each invalidate, not replace the first. */
    frame.data.graphics->pixels[0]=0x123456;
    lib_test_assert(test_window_frame(&window, frames,&frame.frame)==0);
    lib_test_assert(!ack.count);
    lib_test_assert(kvm_window_request_ack(&window)==LIB_STATUS_OK);
    lib_test_assert(kvm_window_consume_mailboxes(&c.logic));
    lib_test_assert(ack.count==1);
    lib_test_assert(ack.pixel==0x123456);
    lib_test_assert(damage_is(0, 0, 1, 1));
    frame.data.graphics->pixels[63]=0x123456;
    present_frame(&c,&frame.frame);
    lib_test_assert(invalidations==before+2 && invalidated.left==7 && invalidated.top==7);
    lib_test_assert(surface_bits[0]==0x123456 && surface_bits[63]==0x123456);
    present_frame(&c,&frame.frame);
    lib_test_assert(invalidations==before+2);
    kvm_window_frame_release(&frame);
    lib_test_assert(kvm_window_frame_prepare_text(&frame, 1u, 1u, 1u, LIB_TRUE) == LIB_STATUS_OK);
    frame.data.text->font_height=8; /* Same pixel dimensions as graphics. */
    present_frame(&c,&frame.frame);
    lib_test_assert(c.surface.valid && invalidations==before+3);
    kvm_window_frame_release(&frame);
    lib_test_assert(kvm_window_frame_prepare_graphics(&frame, 8u, 8u, 8u) == LIB_STATUS_OK);
    present_frame(&c,&frame.frame);
    lib_test_assert(c.surface.valid && invalidations==before+3);
    lib_test_assert(damage_is(0, 0, 8, 8));
    check_cursor_damage(&c, &frame);
    before=invalidations;
    /* Font-only and palette-only changes go through the same pixel damage. */
    frame.data.text->cells[0] = kvm_text_glyph(0u, 1u);
    frame.data.text->text_palette[1]=0x123456;
    frame.data.text->font->primary[0]=0x80;
    present_frame(&c,&frame.frame);
    lib_test_assert(invalidations==before+1 && damage_is(0, 0, 1, 1) && surface_bits[0]==0x123456);
    frame.data.text->text_palette[1]=0x654321;
    present_frame(&c,&frame.frame);
    lib_test_assert(invalidations==before+2 && surface_bits[0]==0x654321);
    frame.data.text->font->primary[0]=0;
    present_frame(&c,&frame.frame);
    lib_test_assert(invalidations==before+3 && surface_bits[0]==0);
    /* Text A is skipped by latest-wins; B's full bitmap contains both edits. */
    frame.data.text->font->primary[0]=0x80;
    lib_test_assert(test_window_frame(&window, frames,&frame.frame)==0);
    frame.data.text->cells[frame.data.text->stride] = kvm_text_glyph(0u, 1u);
    present_frame(&c,&frame.frame);
    lib_test_assert(invalidations==before+4 && damage_is(0, 0, 1, 5));
    lib_test_assert(surface_bits[0]==0x654321 && surface_bits[32]==0x654321);
    c.surface.valid=LIB_FALSE; /* Recreated surface must invalidate fully, even same lib_win32_rgb. */
    present_frame(&c,&frame.frame);
    lib_test_assert(invalidations==before+5 && invalidated.right==8 && invalidated.bottom==8);
    /* A changed gap must redraw even when the outer cursor bounds are equal. */
    frame.data.text->cursor_mode=KVM_CURSOR_SOURCE;
    frame.data.text->cursor_phase=LIB_TRUE;
    frame.data.text->cursor[0]=(kvm_text_cursor_span){0u,1u};
    frame.data.text->cursor[1]=(kvm_text_cursor_span){3u,1u};
    present_frame(&c,&frame.frame);
    before=invalidations;
    frame.data.text->cursor[0].height=2u;
    present_frame(&c,&frame.frame);
    lib_test_assert(invalidations==before+2 && previous_invalidated.top==invalidated.top &&
        previous_invalidated.bottom==invalidated.bottom);
    lib_u32 full = full_invalidations;
    window.content_policy = KVM_WINDOW_CONTENT_ADAPTIVE;
    c.geometry.client_width = c.geometry.client_height = 16;
    frame.data.text->cursor_phase = LIB_FALSE;
    frame.data.text->text_rows = 1;
    selection_ok = 1;
    present_frame(&c, &frame.frame);
    lib_test_assert(full_invalidations == full + 1u);
    frame.data.text->font->primary[0] = 0;
    present_frame(&c, &frame.frame);
    lib_test_assert(full_invalidations == full + 1u && damage_is(4, 6, 5, 7));
    /* A failed HOST timer transition follows the existing terminal path. */
    frame.data.text->cursor_mode=KVM_CURSOR_HOST;
    timer_ok=0;
    ack.count=0;
    lib_test_assert(test_window_frame(&window, frames,&frame.frame)==LIB_STATUS_OK);
    lib_test_assert(kvm_window_request_ack(&window)==LIB_STATUS_OK);
    lib_test_assert(!kvm_window_consume_mailboxes(&c.logic));
    lib_test_assert(!ack.count);
    lib_test_assert(window.base.stopping && window.base.failure==LIB_STATUS_IO_ERROR);
    timer_ok=1;
    lib_test_assert(kvm_component_destroy(&window.base)==0);
    kvm_window_frame_release(&frame);
}
typedef struct binding_attempt {
    lib_win32_hwnd window;
    lib_status result;
} binding_attempt;

static void try_binding(void *p, const base_sync_task *task)
{
    binding_attempt *attempt = p;
    (void)task;
    attempt->result = mouse_bind(attempt->window, LIB_TRUE);
}

static void check_competing_bindings(void)
{
    base_sync_task *first = LIB_NULL, *second = LIB_NULL;
    binding_attempt a = {(lib_win32_hwnd)1, LIB_STATUS_IO_ERROR};
    binding_attempt b = {(lib_win32_hwnd)2, LIB_STATUS_IO_ERROR};
    lib_u32 registrations = raw_registrations;
    lib_test_assert(base_sync_event_create(BASE_SYNC_EVENT_AUTO_RESET, &registration_entered) == LIB_STATUS_OK);
    lib_test_assert(base_sync_event_create(BASE_SYNC_EVENT_AUTO_RESET, &registration_continue) == LIB_STATUS_OK);
    lib_test_assert(base_sync_task_create(try_binding, &a, &first) == LIB_STATUS_OK);
    lib_test_assert(base_sync_event_wait(registration_entered, 5000u) == BASE_SYNC_WAIT_SIGNALED);
    /* First query saw empty; keep its update pending while the second enters. */
    lib_test_assert(base_sync_event_create(BASE_SYNC_EVENT_AUTO_RESET, &registration_attempt) == LIB_STATUS_OK);
    lib_test_assert(base_sync_task_create(try_binding, &b, &second) == LIB_STATUS_OK);
    lib_test_assert(base_sync_event_wait(registration_attempt, 5000u) == BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(base_sync_event_signal(registration_continue) == LIB_STATUS_OK);
    lib_test_assert(base_sync_task_destroy(first) == LIB_STATUS_OK);
    lib_test_assert(base_sync_task_destroy(second) == LIB_STATUS_OK);
    lib_test_assert(a.result == LIB_STATUS_OK && b.result == LIB_STATUS_INVALID_STATE);
    lib_test_assert(raw_registrations == registrations + 1u && raw_binding.hwndTarget == a.window);
    lib_test_assert(mouse_bind(b.window, LIB_FALSE) == LIB_STATUS_OK && raw_binding.hwndTarget == a.window);
    lib_test_assert(mouse_bind(a.window, LIB_FALSE) == LIB_STATUS_OK && raw_binding.usUsage == 0u);
    base_sync_event_destroy(registration_entered);
    base_sync_event_destroy(registration_continue);
    base_sync_event_destroy(registration_attempt);
    registration_entered = registration_continue = registration_attempt = LIB_NULL;
}

static lib_win32_dword LIB_WIN32_WINAPI idle_worker(void *opaque)
{
    kvm_window *window = opaque;
    kvm_window_win32_state *state = window->worker_state;
    wait_idle_stop(state->stop);
    return 0;
}

static void check_surface_cleanup(void)
{
    static kvm_win32_surface surface;
    lib_test_assert(!win32_window_ensure_surface((lib_win32_hwnd)1,&surface,8,8));
    lib_test_assert(!surface.width && !surface.height && !surface.dc && !surface.pixels);
    lib_test_assert(selections==1 && deleted_bitmaps==1 && deleted_dcs==1);
    selection_ok=1;
    lib_test_assert(win32_window_ensure_surface((lib_win32_hwnd)1,&surface,8,8));
    lib_test_assert(surface.width==8 && selections==2);
    win32_window_destroy_surface(&surface);
    lib_test_assert(selections==2 && deleted_bitmaps==2 && deleted_dcs==2);
    for (cleanup_fault = 1u; cleanup_fault <= 3u; ++cleanup_fault) {
        kvm_win32_window_context failed = { .surface.dc = (lib_win32_hdc)2,
            .surface.bitmap = (lib_win32_hbitmap)3, .surface.previous_bitmap = (lib_win32_hgdiobj)4,
            .transparent_cursor = (lib_win32_hcursor)5 };
        lib_u32 bitmaps = deleted_bitmaps, dcs = deleted_dcs;
        lib_test_assert(kvm_window_platform_destroy(&failed.logic) == LIB_STATUS_IO_ERROR);
        lib_test_assert(deleted_dcs == dcs+1u && deleted_cursors == cleanup_fault);
        lib_test_assert(deleted_bitmaps == bitmaps+(cleanup_fault!=1u));
        lib_test_assert((failed.surface.dc != LIB_NULL) == (cleanup_fault==1u));
        lib_test_assert((failed.surface.bitmap != LIB_NULL) == (cleanup_fault!=3u));
        lib_test_assert((failed.transparent_cursor != LIB_NULL) == (cleanup_fault==3u));
    }
    cleanup_fault = 0u;
}
static void check_capture_bounds(kvm_window *window, kvm_win32_window_context *c, ack_probe *ack)
{
    init_window_probe(window,c,ack,LIB_NULL);
    context=c;
    lib_test_assert(kvm_win32_mouse_refresh_bounds(&c->mouse) && clips==0);
    lib_test_assert(kvm_win32_mouse_capture(&c->mouse,(lib_win32_hwnd)1) == LIB_STATUS_OK);
    lib_test_assert(clipped.left==100 && clipped.top==200 && clipped.right==740 && clipped.bottom==680);
    origin.x=-300; origin.y=50;
    win32_window_proc((lib_win32_hwnd)1,LIB_WIN32_WM_MOVE,0,0);
    lib_test_assert(clipped.left==-300 && clipped.top==50);
    client.right=320; client.bottom=240;
    win32_window_proc((lib_win32_hwnd)1,LIB_WIN32_WM_SIZE,0,0);
    lib_test_assert(clipped.right==20 && clipped.bottom==290);
    c->logic.mouse_buttons=LIB_MOUSE_BUTTON_LEFT; c->logic.motion.remainder_x=7;
    owner=(lib_win32_hwnd)2; notify_loss();
    lib_test_assert(!c->mouse.captured && !c->logic.mouse_buttons && !c->logic.motion.valid);
    lib_test_assert(!c->logic.motion.remainder_x && releases==0 && events==1 && owner==(lib_win32_hwnd)2);
    notify_loss(); lib_test_assert(events==1 && releases==0);
    lib_test_assert(kvm_win32_mouse_capture(&c->mouse,(lib_win32_hwnd)1) == LIB_STATUS_OK);
    c->logic.mouse_buttons=LIB_MOUSE_BUTTON_RIGHT; kvm_window_drop_capture(&c->logic);
    lib_test_assert(releases==1 && events==2 && !c->mouse.captured && !c->logic.mouse_buttons);
    lib_test_assert(kvm_win32_mouse_capture(&c->mouse,(lib_win32_hwnd)1) == LIB_STATUS_OK);
    clip_ok=0; win32_window_proc((lib_win32_hwnd)1,LIB_WIN32_WM_MOVE,0,0);
    lib_test_assert(!c->mouse.captured && releases==2);
    lib_u32 previous=clips;
    win32_window_proc((lib_win32_hwnd)1,LIB_WIN32_WM_MOVE,0,0); lib_test_assert(clips==previous);
    resize_ok=0;
    resize_frame((lib_win32_hwnd)1,c,640,480);
    lib_test_assert(c->logic.layout.client_surface_width==0 && window->base.stopping);
    lib_test_assert(kvm_component_destroy(&window->base)==LIB_STATUS_OK);
    init_window_probe(window,c,ack,LIB_NULL);
    resize_ok=1;
    resize_frame((lib_win32_hwnd)1,c,640,480);
    lib_test_assert(c->logic.layout.client_surface_width==640 && c->logic.layout.client_surface_height==480);
    check_freeze_ack(c);
    c->geometry.client_width=320; c->geometry.client_height=240; client_ok=0;
    kvm_window_platform_measure(&c->logic);
    lib_test_assert(c->geometry.client_width==320 && c->geometry.client_height==240 && window->base.stopping);
    lib_test_assert(kvm_component_destroy(&window->base)==LIB_STATUS_OK);
}

static void check_blink_and_controls(kvm_window *window, kvm_win32_window_context *c, ack_probe *ack,
    kvm_window_frame_storage *cursor_frame)
{
    init_window_probe(window,c,ack,LIB_NULL);
    client_ok=1;
    c->logic.frame = &cursor_frame->frame;
    lib_test_assert(kvm_window_frame_prepare_text(cursor_frame, 80u, 50u, 80u, LIB_TRUE) == LIB_STATUS_OK); cursor_frame->data.text->text_columns=80; cursor_frame->data.text->text_rows=25;
    cursor_frame->data.text->cursor_mode=KVM_CURSOR_HOST; cursor_frame->data.text->font_height=16;
    c->logic.cursor_blink_due=250; c->logic.cursor_blink_visible=1;
    for (ticks=0;ticks<250;++ticks) win32_window_proc((lib_win32_hwnd)1,LIB_WIN32_WM_TIMER,WIN32_WINDOW_CURSOR_TIMER,0);
    lib_test_assert(c->logic.cursor_blink_visible);
    win32_window_proc((lib_win32_hwnd)1,LIB_WIN32_WM_TIMER,WIN32_WINDOW_CURSOR_TIMER,0);
    lib_test_assert(!c->logic.cursor_blink_visible && c->logic.cursor_blink_due==500);
    /* Delayed delivery preserves phase against the original 250ms grid. */
    c->logic.cursor_blink_due=250; c->logic.cursor_blink_visible=1;
    const lib_win32_dword delayed[]={260,500,750,1000};
    for (lib_u32 i=0;i<4;++i) {
        ticks=delayed[i];
        win32_window_proc((lib_win32_hwnd)1,LIB_WIN32_WM_TIMER,WIN32_WINDOW_CURSOR_TIMER,0);
        lib_test_assert(c->logic.cursor_blink_visible == (i % 2 != 0));
        lib_test_assert(c->logic.cursor_blink_due == (i+2)*250);
    }
    c->logic.cursor_blink_visible=0; c->logic.cursor_blink_due=500;
    /* A repeated unfreeze must not restart the native timer or reset phase. */
    lib_u32 starts_before=timer_starts, stops_before=timer_stops;
    for (ticks=300;ticks<500;ticks+=50) {
        lib_test_assert(kvm_window_set_frozen(window, LIB_FALSE)==LIB_STATUS_OK);
        lib_test_assert(kvm_window_consume_mailboxes(&c->logic));
        lib_test_assert(!c->logic.cursor_blink_visible && c->logic.cursor_blink_due==500);
        lib_test_assert(timer_starts==starts_before && timer_stops==stops_before);
    }
    c->logic.mode.frozen=1; ticks=500; win32_window_proc((lib_win32_hwnd)1,LIB_WIN32_WM_TIMER,WIN32_WINDOW_CURSOR_TIMER,0);
    lib_test_assert(!c->logic.cursor_blink_visible);
    c->logic.mode.frozen=0; c->logic.cursor_blink_due=10; ticks=0xfffffff0u;
    win32_window_proc((lib_win32_hwnd)1,LIB_WIN32_WM_TIMER,WIN32_WINDOW_CURSOR_TIMER,0); lib_test_assert(!c->logic.cursor_blink_visible);
    ticks=10; win32_window_proc((lib_win32_hwnd)1,LIB_WIN32_WM_TIMER,WIN32_WINDOW_CURSOR_TIMER,0); lib_test_assert(c->logic.cursor_blink_visible);
    cursor_frame->data.text->cursor_mode=KVM_CURSOR_DISABLED; ticks=1000;
    win32_window_proc((lib_win32_hwnd)1,LIB_WIN32_WM_TIMER,WIN32_WINDOW_CURSOR_TIMER,0); lib_test_assert(c->logic.cursor_blink_visible);
    lib_test_assert(kvm_window_set_frozen(window, LIB_FALSE)==LIB_STATUS_OK);
    lib_test_assert(kvm_window_consume_mailboxes(&c->logic));
    lib_test_assert(focus_requests==1 && foreground_requests==1 && !c->mouse.captured);
    lib_test_assert(kvm_component_destroy(&window->base) == LIB_STATUS_OK);
    /* A release callback faults mid-FIFO: later controls and frame stay untouched. */
    init_window_probe(window,c,ack,LIB_NULL);
    c->logic.mode.frozen=0; c->logic.mouse_buttons=LIB_MOUSE_BUTTON_LEFT;
    reject_input=1; foreground_requests=0;
    lib_test_assert(kvm_window_release_mouse(window)==0);
    lib_test_assert(kvm_window_set_frozen(window, LIB_TRUE)==0);
    lib_test_assert(kvm_window_set_frozen(window, LIB_FALSE)==0);
    lib_test_assert(test_window_frame(window, frames,c->logic.frame)==0);
    win32_window_proc((lib_win32_hwnd)1,WIN32_WINDOW_MAILBOX_READY,0,0);
    lib_test_assert(window->base.stopping && !c->logic.mode.frozen && !foreground_requests);
    lib_test_assert(window->base.mailboxes.control_count==2);
    lib_test_assert(kvm_component_mailboxes_take_frame(&window->base.mailboxes, LIB_NULL) != LIB_NULL);
    kvm_component_mailboxes_finish_frame(&window->base.mailboxes, LIB_FALSE);
    lib_test_assert(kvm_component_destroy(&window->base) == LIB_STATUS_OK);
    init_window_probe(window,c,ack,LIB_NULL);
    c->logic.mouse_buttons=0; reject_input=0;
    c->mouse.captured=LIB_TRUE; c->mouse.window=(lib_win32_hwnd)1; owner=(lib_win32_hwnd)1;
    release_ok=0;
    lib_test_assert(kvm_window_set_frozen(window, LIB_TRUE)==LIB_STATUS_OK);
    lib_test_assert(kvm_window_set_frozen(window, LIB_FALSE)==LIB_STATUS_OK);
    lib_test_assert(!kvm_window_consume_mailboxes(&c->logic));
    /* A native release failure is terminal before the freeze state changes. */
    lib_test_assert(!c->logic.mode.frozen && window->base.mailboxes.control_count==1);
    lib_test_assert(window->base.failure==LIB_STATUS_IO_ERROR && window->base.stopping);
    lib_test_assert(!c->mouse.captured);
    lib_test_assert(kvm_component_destroy(&window->base)==LIB_STATUS_OK);
}

static void expect_motion(kvm_win32_window_context *c, lib_i32 width, lib_i32 height,
    lib_i32 expected_x, lib_i32 expected_y)
{
    lib_i32 dx, dy;
    lib_test_assert(kvm_win32_mouse_move(&c->mouse,&c->logic, 1, width, height,
        640, 480, &dx, &dy));
    lib_test_assert(dx == expected_x && dy == expected_y);
}

static void check_button_and_wheel_order(kvm_win32_window_context *c)
{
    /* Buttons retain their legacy route and do not re-read/double motion. */
    const lib_win32_uint buttons[][4] = {
        {LIB_WIN32_WM_LBUTTONDOWN, LIB_WIN32_WM_LBUTTONUP, LIB_WIN32_WM_LBUTTONDBLCLK, 0},
        {LIB_WIN32_WM_RBUTTONDOWN, LIB_WIN32_WM_RBUTTONUP, LIB_WIN32_WM_RBUTTONDBLCLK, 0},
        {LIB_WIN32_WM_MBUTTONDOWN, LIB_WIN32_WM_MBUTTONUP, LIB_WIN32_WM_MBUTTONDBLCLK, 0},
        {LIB_WIN32_WM_XBUTTONDOWN, LIB_WIN32_WM_XBUTTONUP, LIB_WIN32_WM_XBUTTONDBLCLK, 1u << 16},
        {LIB_WIN32_WM_XBUTTONDOWN, LIB_WIN32_WM_XBUTTONUP, LIB_WIN32_WM_XBUTTONDBLCLK, 2u << 16}
    };
    for (lib_size i = 0; i < sizeof(buttons) / sizeof(buttons[0]); ++i) {
        const lib_u32 reads_before = raw_reads, before = events;
        win32_window_proc((lib_win32_hwnd)1, buttons[i][0], buttons[i][3], 0);
        lib_test_assert(c->logic.mouse_buttons == (1u << i) && last_mouse.data.mouse.buttons == (1u << i));
        lib_test_assert(!last_mouse.data.mouse.double_click);
        win32_window_proc((lib_win32_hwnd)1, buttons[i][1], buttons[i][3], 0);
        win32_window_proc((lib_win32_hwnd)1, buttons[i][1], buttons[i][3], 0);
        lib_test_assert(!c->logic.mouse_buttons && !last_mouse.data.mouse.buttons);
        lib_test_assert(events==before+2 && raw_reads==reads_before);
        lib_test_assert(kvm_window_queue_mouse(&c->logic, 1, 0));
        lib_test_assert(!kvm_window_queue_mouse(&c->logic, 2, 0));
        win32_window_proc((lib_win32_hwnd)1, buttons[i][2], buttons[i][3], 0);
        lib_test_assert(events == before + 4 && previous_mouse.data.mouse.delta_x == 3 &&
            !previous_mouse.data.mouse.buttons && !previous_mouse.data.mouse.double_click);
        lib_test_assert(last_mouse.data.mouse.buttons == (1u << i) && last_mouse.data.mouse.double_click);
        win32_window_proc((lib_win32_hwnd)1, buttons[i][1], buttons[i][3], 0);
        lib_test_assert(events == before + 5 && !last_mouse.data.mouse.buttons &&
            !last_mouse.data.mouse.double_click && raw_reads == reads_before);
    }
    win32_window_proc((lib_win32_hwnd)1, LIB_WIN32_WM_MBUTTONDOWN, 0, 0);
    const lib_u32 before = events;
    lib_test_assert(kvm_window_queue_mouse(&c->logic, 3, -1));
    lib_test_assert(!kvm_window_queue_mouse(&c->logic, 4, -2));
    win32_window_proc((lib_win32_hwnd)1, LIB_WIN32_WM_MOUSEWHEEL, 30u << 16, 0);
    lib_test_assert(events == before + 2 && previous_mouse.data.mouse.delta_x == 7 &&
        previous_mouse.data.mouse.delta_y == -3 && previous_mouse.data.mouse.buttons == LIB_MOUSE_BUTTON_MIDDLE);
    lib_test_assert(last_mouse.data.mouse.wheel_y == 30 && !last_mouse.data.mouse.wheel_x &&
        !mouse_dx && !mouse_dy && last_mouse.data.mouse.buttons == LIB_MOUSE_BUTTON_MIDDLE);
    win32_window_proc((lib_win32_hwnd)1, LIB_WIN32_WM_MOUSEHWHEEL, (lib_u32)-60 << 16, 0);
    lib_test_assert(last_mouse.data.mouse.wheel_x == -60 && !last_mouse.data.mouse.wheel_y);
    win32_window_proc((lib_win32_hwnd)1, LIB_WIN32_WM_XBUTTONDOWN, 1u << 16, 0);
    lib_test_assert(last_mouse.data.mouse.buttons == (LIB_MOUSE_BUTTON_MIDDLE | LIB_MOUSE_BUTTON_X1));
}

static void flush_raw_packet(kvm_win32_window_context *c)
{
    win32_window_proc((lib_win32_hwnd)1, LIB_WIN32_WM_INPUT, 0, 1);
    kvm_window_flush_mouse(&c->logic);
}

static void check_raw_delivery(kvm_window *window, kvm_win32_window_context *c)
{
    lib_i32 dx, dy;
    /* Legacy coordinates never deliver motion; LIB_WIN32_WM_INPUT is the one entry. */
    lib_u32 before=events, reads_before=raw_reads;
    win32_window_proc((lib_win32_hwnd)1,LIB_WIN32_WM_MOUSEMOVE,0,lib_win32_make_lparam(32767,32767));
    lib_test_assert(events==before && raw_reads==reads_before);
    flush_raw_packet(c);
    lib_test_assert(events==before+1 && raw_reads==reads_before+1);
    c->geometry.client_width = 1280;
    c->geometry.client_height = 960;
    flush_raw_packet(c);
    lib_test_assert(mouse_dx == 2 && mouse_dy == -1);
    c->logic.component->content_policy = KVM_WINDOW_CONTENT_ADAPTIVE;
    flush_raw_packet(c);
    lib_test_assert(mouse_dx == 4 && mouse_dy == -2);
    c->logic.component->content_policy = KVM_WINDOW_CONTENT_SCALE;
    c->geometry.client_width = 640;
    c->geometry.client_height = 480;
    check_button_and_wheel_order(c);
    /* Clipping loss is detected on the next raw packet; no later content. */
    clipped.right+=100;
    win32_window_proc((lib_win32_hwnd)1,LIB_WIN32_WM_INPUT,0,1);
    lib_test_assert(!c->mouse.captured && raw_binding.usUsage==0 && !last_mouse.data.mouse.buttons);
    before=events;
    win32_window_proc((lib_win32_hwnd)1,LIB_WIN32_WM_INPUT,0,1);
    lib_test_assert(events==before);
    lib_test_assert(kvm_win32_mouse_capture(&c->mouse,(lib_win32_hwnd)1)==0);
    win32_window_proc((lib_win32_hwnd)1,LIB_WIN32_WM_ACTIVATEAPP,LIB_WIN32_FALSE,0);
    lib_test_assert(!c->mouse.captured);
    lib_test_assert(kvm_win32_mouse_capture(&c->mouse,(lib_win32_hwnd)1)==0);
    c->logic.mode.fullscreen = LIB_TRUE;
    win32_window_proc((lib_win32_hwnd)1, LIB_WIN32_WM_KILLFOCUS, 0, 0);
    win32_window_proc((lib_win32_hwnd)1, LIB_WIN32_WM_ACTIVATEAPP, LIB_WIN32_FALSE, 0);
    lib_test_assert(c->mouse.captured && !window->keep_mouse_capture_on_unfocus);
    c->logic.mode.fullscreen = LIB_FALSE;
    win32_window_proc((lib_win32_hwnd)1, LIB_WIN32_WM_KILLFOCUS, 0, 0);
    lib_test_assert(!c->mouse.captured);
    lib_test_assert(kvm_win32_mouse_capture(&c->mouse,(lib_win32_hwnd)1)==0);
    window->keep_mouse_capture_on_unfocus = LIB_TRUE;
    win32_window_proc((lib_win32_hwnd)1, LIB_WIN32_WM_LBUTTONDBLCLK, 0, 0);
    lib_test_assert(last_mouse.data.mouse.double_click);
    before = events;
    c->logic.motion.valid = LIB_TRUE;
    lib_u32 resets = input_resets;
    win32_window_proc((lib_win32_hwnd)1, LIB_WIN32_WM_KILLFOCUS, 0, 0);
    win32_window_proc((lib_win32_hwnd)1, LIB_WIN32_WM_ACTIVATEAPP, LIB_WIN32_FALSE, 0);
    lib_test_assert(c->mouse.captured && owner == (lib_win32_hwnd)1 && raw_binding.usUsage);
    lib_test_assert(!c->logic.mouse_buttons && !c->logic.motion.valid && !last_mouse.data.mouse.double_click);
    lib_test_assert(events == before + 1u && input_resets == resets + 2u);
    owner = (lib_win32_hwnd)2;
    win32_window_proc((lib_win32_hwnd)1, LIB_WIN32_WM_CAPTURECHANGED, 0, (lib_win32_lparam)owner);
    lib_test_assert(!c->mouse.captured && owner == (lib_win32_hwnd)2 && !raw_binding.usUsage);
    owner = LIB_NULL;
    before = events;
    lib_test_assert(kvm_win32_mouse_capture(&c->mouse,(lib_win32_hwnd)1)==0);
    raw_read_ok=0;
    win32_window_proc((lib_win32_hwnd)1,LIB_WIN32_WM_INPUT,0,1);
    lib_test_assert(!c->mouse.captured && events==before);
    raw_read_ok=1;
    lib_test_assert(kvm_win32_mouse_capture(&c->mouse,(lib_win32_hwnd)1)==0);
    raw_size=sizeof(lib_win32_raw_input_header);
    lib_test_assert(!kvm_win32_mouse_move(&c->mouse,&c->logic,1,640,480,640,480,&dx,&dy));
    raw_size=sizeof(lib_win32_raw_input);
    lib_test_assert(kvm_win32_mouse_release(&c->mouse)==0);
}

static void check_raw_motion(kvm_window *window, kvm_win32_window_context *c, ack_probe *ack)
{
    /* Relative packets continue even at a clipped pointer edge, without warps. */
    release_ok=1; clip_ok=1;
    client.right=640; client.bottom=480; origin.x=-900; origin.y=80;
    kvm_component_options options={.input_sink=input,.input_context=ack,.failure_sink=failure};
    lib_test_assert(kvm_component_initialize(&window->base, &options, join, dispose)==0);
    c->window=(lib_win32_hwnd)1; c->logic.component=window; c->logic.mode.frozen=0; c->logic.mouse_buttons=0;
    c->geometry.client_width=c->surface.width=640; c->geometry.client_height=c->surface.height=480;
    raw_record.header.dwType=LIB_WIN32_RIM_TYPEMOUSE;
    raw_record.header.hDevice=(lib_win32_handle)1;
    lib_test_assert(kvm_win32_mouse_capture(&c->mouse,(lib_win32_hwnd)1)==0);
    lib_test_assert(raw_registrations>0 && raw_binding.hwndTarget==(lib_win32_hwnd)1);
    lib_i32 dx,dy, total=0;
    for(lib_u32 i=0;i<100;++i) {
        raw_record.data.mouse.lLastX=20; raw_record.data.mouse.lLastY=-10;
        lib_test_assert(kvm_win32_mouse_move(&c->mouse,&c->logic,1,640,480,640,480,&dx,&dy));
        lib_test_assert(dx==20 && dy==-10); total+=dx;
    }
    lib_test_assert(total==2000);
    raw_record.data.mouse.lLastX=1; raw_record.data.mouse.lLastY=0;
    for(lib_u32 i=0;i<2;++i) {
        lib_test_assert(kvm_win32_mouse_move(&c->mouse,&c->logic,1,1280,960,640,480,&dx,&dy));
        lib_test_assert(dx==(lib_i32)i && dy==0);
    }
    raw_record.data.mouse.lLastX=-1;
    lib_test_assert(kvm_win32_mouse_move(&c->mouse,&c->logic,1,1280,960,640,480,&dx,&dy) && dx==0);
    lib_test_assert(kvm_win32_mouse_move(&c->mouse,&c->logic,1,1280,960,640,480,&dx,&dy) && dx==-1);
    /* Absolute samples: first anchors, repeated positions are zero, left stays left. */
    raw_record.data.mouse.usFlags=LIB_WIN32_MOUSE_MOVE_ABSOLUTE | LIB_WIN32_MOUSE_VIRTUAL_DESKTOP;
    raw_record.data.mouse.lLastX=40209; raw_record.data.mouse.lLastY=30969;
    expect_motion(c, 640, 480, 0, 0);
    expect_motion(c, 640, 480, 0, 0);
    raw_record.data.mouse.lLastX=40072;
    expect_motion(c, 640, 480, -137, 0);
    raw_record.data.mouse.lLastX=39936;
    expect_motion(c, 640, 480, -136, 0);
    expect_motion(c, 640, 480, 0, 0);
    raw_record.data.mouse.lLastX+=10; raw_record.data.mouse.lLastY-=10;
    expect_motion(c, 320, 240, 20, -20);
    /* Device, absolute coordinate space and desktop size changes cannot jump. */
    raw_record.header.hDevice=(lib_win32_handle)2; raw_record.data.mouse.lLastX=100;
    expect_motion(c, 640, 480, 0, 0);
    raw_record.data.mouse.usFlags=LIB_WIN32_MOUSE_MOVE_ABSOLUTE;
    raw_record.data.mouse.lLastX=500;
    expect_motion(c, 640, 480, 0, 0);
    desktop_width=1920; desktop_height=1080;
    raw_record.data.mouse.lLastX=32768; raw_record.data.mouse.lLastY=32768;
    expect_motion(c, 640, 480, 0, 0);
    raw_record.data.mouse.lLastX=65535; raw_record.data.mouse.lLastY=65535;
    expect_motion(c, 640, 480, 960, 540);
    raw_record.data.mouse.lLastX=65536;
    lib_test_assert(!kvm_win32_mouse_move(&c->mouse,&c->logic,1,640,480,640,480,&dx,&dy));
    raw_record.data.mouse.lLastX=100;
    client.right=320; origin.x=100;
    win32_window_update_clip(c);
    lib_test_assert(c->mouse.captured);
    expect_motion(c, 320, 480, 0, 0);
    kvm_window_drop_capture(&c->logic);
    lib_test_assert(!c->mouse.captured && raw_binding.usUsage==0);
    lib_test_assert(kvm_win32_mouse_capture(&c->mouse,(lib_win32_hwnd)1)==0);
    raw_record.data.mouse.lLastX=30000;
    expect_motion(c, 320, 480, 0, 0);
    raw_record.data.mouse.usFlags=0; raw_record.data.mouse.lLastX=4; raw_record.data.mouse.lLastY=-2;
    expect_motion(c, 640, 480, 4, -2);
    check_raw_delivery(window, c);
}

static void check_registration_and_clipping(kvm_window *window, kvm_win32_window_context *c)
{
    /* Registration failures/foreign consumers are never stolen or hidden. */
    raw_query_ok=0;
    lib_test_assert(kvm_win32_mouse_capture(&c->mouse,(lib_win32_hwnd)1)==LIB_STATUS_IO_ERROR && !c->mouse.captured);
    raw_query_ok=1;
    raw_binding=(lib_win32_raw_input_device){1,2,0,(lib_win32_hwnd)2};
    lib_u32 registrations_before=raw_registrations;
    lib_test_assert(kvm_win32_mouse_capture(&c->mouse,(lib_win32_hwnd)1)==LIB_STATUS_INVALID_STATE);
    lib_test_assert(raw_binding.hwndTarget==(lib_win32_hwnd)2 && raw_registrations==registrations_before);
    raw_binding=(lib_win32_raw_input_device){0};
    raw_register_ok=0;
    lib_test_assert(kvm_win32_mouse_capture(&c->mouse,(lib_win32_hwnd)1)==LIB_STATUS_IO_ERROR && !c->mouse.captured);
    raw_register_ok=1;
    lib_test_assert(kvm_win32_mouse_capture(&c->mouse,(lib_win32_hwnd)1)==0);
    raw_binding.hwndTarget=(lib_win32_hwnd)2;
    lib_u32 removals_before=raw_removals;
    lib_test_assert(kvm_win32_mouse_release(&c->mouse)==0);
    lib_test_assert(raw_binding.hwndTarget==(lib_win32_hwnd)2 && raw_removals==removals_before);
    raw_binding=(lib_win32_raw_input_device){0};
    lib_test_assert(kvm_win32_mouse_capture(&c->mouse,(lib_win32_hwnd)1)==0);
    raw_remove_ok=0;
    lib_test_assert(kvm_win32_mouse_release(&c->mouse)==LIB_STATUS_IO_ERROR && !c->mouse.captured);
    raw_remove_ok=1; raw_binding=(lib_win32_raw_input_device){0};
    /* Failed native activation must give back the reservation, without clipping. */
    for (lib_u32 i = 0u; i < 2u; ++i) {
        lib_u32 before_clips = clips;
        owner = focused = LIB_NULL;
        focus_ok = i != 0u; capture_ok = 0;
        lib_test_assert(kvm_win32_mouse_capture(&c->mouse, (lib_win32_hwnd)1) == LIB_STATUS_INVALID_STATE);
        lib_test_assert(!c->mouse.captured && raw_binding.usUsage == 0u && clips == before_clips);
    }
    focus_ok = capture_ok = 1;
    /* Capture succeeded, but activation was lost before the final check. */
    lose_focus_on_capture = LIB_TRUE;
    for (lib_u32 i = 0u; i < 4u; ++i) {
        lib_u32 before_releases = releases, before_clips = clips;
        replace_capture = i == 1u;
        release_ok = i != 2u;
        raw_remove_ok = i != 3u;
        lib_test_assert(kvm_win32_mouse_capture(&c->mouse, (lib_win32_hwnd)1) ==
            (i < 2u ? LIB_STATUS_INVALID_STATE : LIB_STATUS_IO_ERROR));
        lib_test_assert(!c->mouse.captured && clips == before_clips);
        lib_test_assert(releases == before_releases + (replace_capture ? 0u : 1u));
        lib_test_assert(owner == (replace_capture ? (lib_win32_hwnd)2 : LIB_NULL));
        lib_test_assert(raw_binding.usUsage == (raw_remove_ok ? 0u : 2u));
        raw_binding = (lib_win32_raw_input_device){0};
    }
    lose_focus_on_capture = replace_capture = LIB_FALSE;
    release_ok = raw_remove_ok = 1;
    /* Native clipping truncates a client larger than a small RDP desktop. */
    clip_to_desktop=LIB_TRUE;
    client=(lib_win32_rect){0,0,1280,960}; origin=(lib_win32_point){100,100};
    lib_test_assert(kvm_win32_mouse_capture(&c->mouse,(lib_win32_hwnd)1)==LIB_STATUS_OK);
    lib_test_assert(c->mouse.bounds.right==600 && c->mouse.bounds.bottom==500);
    raw_record=(lib_win32_raw_input){0};
    raw_record.header.dwType=LIB_WIN32_RIM_TYPEMOUSE;
    raw_record.data.mouse.lLastX=2;
    lib_i32 clipped_dx, clipped_dy;
    lib_test_assert(kvm_win32_mouse_move(&c->mouse,&c->logic,1,1280,960,1280,960,&clipped_dx,&clipped_dy));
    lib_test_assert(clipped_dx==2 && clipped_dy==0 && c->mouse.captured);
    lib_test_assert(kvm_win32_mouse_release(&c->mouse)==LIB_STATUS_OK);
    clip_to_desktop=LIB_FALSE;
    clip_query_fails=LIB_TRUE;
    lib_test_assert(kvm_win32_mouse_capture(&c->mouse,(lib_win32_hwnd)1)==LIB_STATUS_IO_ERROR);
    lib_test_assert(!c->mouse.captured && owner==LIB_NULL && raw_binding.usUsage==0u);
    clip_query_fails=LIB_FALSE;
    contend_on_callback = LIB_TRUE;
    lib_test_assert(kvm_win32_mouse_capture(&c->mouse, (lib_win32_hwnd)1) == LIB_STATUS_OK);
    lib_test_assert(kvm_win32_mouse_release(&c->mouse) == LIB_STATUS_OK);
    contend_on_callback = LIB_FALSE;
    check_competing_bindings();
    lib_test_assert(kvm_component_destroy(&window->base)==0);
}


int main(int argc, char **argv)
{
    kvm_window_options lifetime_options = {
        .component = { .input_sink = input, .failure_sink = failure } };
    kvm_window *instance = LIB_NULL;
    if (argc == 2) {
        lifetime_fault = (lib_u32)(argv[1][0] - '0');
        lib_test_assert(lib_test_at_exit(unexpected_cleanup) == 0);
        (void)kvm_window_create(&lifetime_options, "", LIB_FALSE, &instance);
        (void)kvm_window_destroy(instance);
        return 90;
    }
    lib_test_assert(kvm_window_create(&lifetime_options, "", LIB_FALSE, &instance) == LIB_STATUS_IO_ERROR);
    lib_test_assert(instance == LIB_NULL && closed_handles == 3u);
    lifetime_fault = 5u;
    lib_test_assert(kvm_window_create(&lifetime_options, "", LIB_FALSE, &instance) == LIB_STATUS_OK);
    lib_test_assert(kvm_window_destroy(instance) == LIB_STATUS_IO_ERROR && closed_handles == 6u);
    lifetime_fault = 0u;
    check_sizing_policy();
    lib_test_assert(kvm_frame_exchange_create(sizeof(kvm_window_frame_storage),
        kvm_window_frame_retire, &frames) == LIB_STATUS_OK);
    kvm_win32_window_context title_context = { .window=(lib_win32_hwnd)1 };
    lib_test_assert(kvm_window_platform_title(&title_context.logic,"\xe6\xb5\x8b\xf0\x9f\x8e\xb5"));
    lib_test_assert(title_calls==1u && title_text[0]==0x6d4bu && title_text[1]==0xd83cu &&
        title_text[2]==0xdfb5u && title_text[3]==0u);
    lib_test_assert(!kvm_window_platform_title(&title_context.logic,"\xc0\xaf") && title_calls==1u);
    check_unknown_control();
    check_surface_cleanup();
    static kvm_window window;
    static kvm_win32_window_context c;
    ack_probe ack;
    static kvm_window_frame_storage cursor_frame;
    check_capture_bounds(&window, &c, &ack);
    check_blink_and_controls(&window, &c, &ack, &cursor_frame);
    check_raw_motion(&window, &c, &ack);
    check_registration_and_clipping(&window, &c);
    check_fullscreen(KVM_WINDOW_CONTENT_SCALE, LIB_TRUE);
    check_fullscreen(KVM_WINDOW_CONTENT_ADAPTIVE, LIB_TRUE);
    check_fullscreen(KVM_WINDOW_CONTENT_SCALE, LIB_FALSE);
    check_fullscreen(KVM_WINDOW_CONTENT_ADAPTIVE, LIB_FALSE);
    check_ack_dispatch();
    check_surface_damage();
    check_adaptive_drag();
    check_split_paint();
    kvm_frame_exchange_destroy(frames);
    kvm_window_frame_release(&cursor_frame);
    return 0;
}
