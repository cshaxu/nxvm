#include "../capture_interface.h"
#include "lib/base/sync_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/test_interface.h"
#include "lib/types/os_scalar_interface.h"
#include "lib/types/os_window_interface.h"
#include "lib/types/os_sync_interface.h"
#include "lib/window/win32/geometry.h"
#include "../../fixtures/lifetime_interface.h"

lib_test_window_host host = { .client={0,0,640,480}, .origin={100,200}, .arranged_available=LIB_TRUE,
    .release_ok=1,.clip_ok=1,.resize_ok=1,.title_ok=1,.client_ok=1,.timer_ok=1,.raw_read_ok=1 };

static lib_win32_dword LIB_WIN32_WINAPI idle_worker(void *opaque);
static lib_u32 event_number;
static lib_win32_handle create_start_event(lib_win32_security_attributes *security,
    lib_win32_bool manual, lib_win32_bool initial, const char *name)
{
    if (lifetime_fault == 6u + event_number++) return LIB_NULL;
    return lib_win32_create_event_a(security, manual, initial, name);
}
static lib_win32_handle LIB_WIN32_WINAPI create_idle_thread(lib_win32_security_attributes *security,
    lib_size stack, lib_win32_thread_start_routine entry, void *opaque, lib_win32_dword flags,
    lib_win32_dword *identity)
{
    (void)entry;
    if (lifetime_fault == 8u) return LIB_NULL;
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
    ++host.closed_handles;
    lib_test_assert(lib_win32_close_handle(handle));
    return lifetime_fault == 5u ? LIB_WIN32_FALSE : LIB_WIN32_TRUE;
}
#undef lib_win32_create_event_a
#define lib_win32_create_event_a create_start_event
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

static lib_bool clip_query_fails;

static lib_win32_raw_input_device raw_binding;
static lib_u32 raw_registrations, raw_removals;
static lib_i32 raw_register_ok=1, raw_query_ok=1, raw_remove_ok=1;
static lib_win32_uint raw_size=sizeof(lib_win32_raw_input);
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
    lib_test_assert(h != LIB_NULL && command==LIB_WIN32_RID_INPUT && *size==sizeof(lib_win32_raw_input));
    lib_test_assert(header==sizeof(lib_win32_raw_input_header)); ++host.raw_reads;
    if (!host.raw_read_ok) return (lib_win32_uint)-1;
    *(lib_win32_raw_input *)data=*(lib_win32_raw_input *)h; return raw_size;
}
static lib_i32 LIB_WIN32_WINAPI metrics(lib_i32 index)
{
    lib_test_assert(index==LIB_WIN32_SM_CXSCREEN || index==LIB_WIN32_SM_CYSCREEN ||
        index==LIB_WIN32_SM_CXVIRTUALSCREEN || index==LIB_WIN32_SM_CYVIRTUALSCREEN);
    return index==LIB_WIN32_SM_CXSCREEN || index==LIB_WIN32_SM_CXVIRTUALSCREEN ? host.desktop.x : host.desktop.y;
}
static lib_win32_bool LIB_WIN32_WINAPI get_clip(lib_win32_rect *r) { if(clip_query_fails) return LIB_WIN32_FALSE; lib_win32_rect_store(r, &host.clipped); return LIB_WIN32_TRUE; }

static lib_i32 focus_ok=1, capture_ok=1;
static lib_bool lose_focus_on_capture, replace_capture;

static lib_win32_uint_ptr LIB_WIN32_WINAPI start_timer(lib_win32_hwnd w,lib_win32_uint_ptr id,lib_win32_uint ms,lib_win32_timer_proc fn)
{ (void)w; lib_test_assert(id==1 && ms==250 && !fn); ++host.timer_starts; return host.timer_ok ? id : 0; }
static lib_win32_bool LIB_WIN32_WINAPI stop_timer(lib_win32_hwnd w,lib_win32_uint_ptr id)
{ (void)w; lib_test_assert(id==1); ++host.timer_stops; return host.timer_ok; }
static lib_i32 selection_ok;
static lib_u32 cleanup_fault, deleted_cursors;
static lib_u32 selections, deleted_bitmaps, deleted_dcs;

static lib_win32_bool LIB_WIN32_WINAPI paint_margin(lib_win32_hdc dc, lib_i32 x, lib_i32 y,
    lib_i32 w, lib_i32 h, lib_win32_dword operation)
{
    (void)dc;
    lib_test_assert(operation == LIB_WIN32_BLACKNESS);
    lib_test_assert(w > 0 && h > 0);
    lib_test_assert(x + w <= host.paint_x || x >= host.paint_x + 8 ||
        y + h <= host.paint_y || y >= host.paint_y + 16);
    ++host.margins;
    return !host.fail_margin;
}
static lib_win32_bool LIB_WIN32_WINAPI paint_body(lib_win32_hdc dc, lib_i32 x, lib_i32 y,
    lib_i32 w, lib_i32 h, lib_win32_hdc source, lib_i32 sx, lib_i32 sy,
    lib_i32 sw, lib_i32 sh, lib_win32_dword operation)
{
    (void)dc; (void)source; (void)sx; (void)sy; (void)sw; (void)sh; (void)operation;
    lib_test_assert(x == host.paint_x && y == host.paint_y && w == 8 && h == 16);
    lib_memory_set(host.painted, 0, sizeof(host.painted));
    return LIB_WIN32_TRUE;
}
static lib_win32_bool LIB_WIN32_WINAPI paint_cursor(lib_win32_hdc dc, const lib_win32_rect *r)
{
    (void)dc;
    lib_test_assert(r->left >= host.paint_x && r->right <= host.paint_x + 8 &&
        r->top >= host.paint_y && r->bottom <= host.paint_y + 16);
    for (lib_i32 y = r->top; y < r->bottom; ++y)
        for (lib_i32 x = r->left; x < r->right; ++x) host.painted[(y - host.paint_y) * 8 + x - host.paint_x] ^= 1u;
    return LIB_WIN32_TRUE;
}
static lib_win32_hdc LIB_WIN32_WINAPI surface_dc(lib_win32_hwnd w) { (void)w; return (lib_win32_hdc)1; }
static lib_win32_hdc LIB_WIN32_WINAPI compatible_dc(lib_win32_hdc d) { (void)d; return (lib_win32_hdc)2; }
static lib_win32_hbitmap LIB_WIN32_WINAPI bitmap(lib_win32_hdc d,const lib_win32_bitmapinfo *i,lib_win32_uint u,void **p,lib_win32_handle s,lib_win32_dword o)
{ (void)d;(void)i;(void)u;(void)s;(void)o;*p=host.surface_bits;return (lib_win32_hbitmap)3; }
static lib_i32 LIB_WIN32_WINAPI release_dc(lib_win32_hwnd w,lib_win32_hdc d) { (void)w;(void)d;return 1; }
static lib_win32_hgdiobj LIB_WIN32_WINAPI select_bitmap(lib_win32_hdc d,lib_win32_hgdiobj o)
{ (void)d;lib_test_assert(o==(lib_win32_hgdiobj)3 || o==(lib_win32_hgdiobj)4);++selections;return selection_ok ? (lib_win32_hgdiobj)4 : LIB_NULL; }
static lib_win32_bool LIB_WIN32_WINAPI delete_bitmap(lib_win32_hgdiobj o) { lib_test_assert(o==(lib_win32_hgdiobj)3);++deleted_bitmaps;return cleanup_fault!=2u; }
static lib_win32_bool LIB_WIN32_WINAPI delete_dc(lib_win32_hdc d) { lib_test_assert(d==(lib_win32_hdc)2);++deleted_dcs;return cleanup_fault!=1u; }
static lib_win32_bool LIB_WIN32_WINAPI delete_cursor(lib_win32_hcursor c) { lib_test_assert(c==(lib_win32_hcursor)5);++deleted_cursors;return cleanup_fault!=3u; }
static lib_win32_dword LIB_WIN32_WINAPI clock_tick(void) { return host.ticks; }

static lib_win32_bool LIB_WIN32_WINAPI invalidate(lib_win32_hwnd w,const lib_win32_rect *r,lib_win32_bool erase)
{ (void)w;lib_test_assert(!erase);++host.invalidations;host.previous_invalidated=host.invalidated;if(r)host.invalidated = lib_win32_rect_value(r);else ++host.full_invalidations;return LIB_WIN32_TRUE; }
static void *context;
static void notify_loss(void);
static lib_bool contend_on_callback;
static void check_callback_contention(void);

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
{ ++host.releases; owner=LIB_NULL; check_callback_contention(); notify_loss(); return host.release_ok; }
static lib_win32_hwnd LIB_WIN32_WINAPI set_focus(lib_win32_hwnd w) { ++host.focus_requests; check_callback_contention(); if(focus_ok)focused=w; return w; }
static lib_win32_bool LIB_WIN32_WINAPI foreground(lib_win32_hwnd w) { (void)w; ++host.foreground_requests; return LIB_WIN32_TRUE; }
static lib_win32_hwnd LIB_WIN32_WINAPI get_focus(void) { return focused; }
static lib_win32_bool LIB_WIN32_WINAPI clip(const lib_win32_rect *r)
{
    ++host.clips;
    if (r) {
        host.clipped = lib_win32_rect_value(r);
        if (host.clip_to_desktop) {
            if (host.clipped.left < 0) host.clipped.left=0;
            if (host.clipped.top < 0) host.clipped.top=0;
            if (host.clipped.right > 600) host.clipped.right=600;
            if (host.clipped.bottom > 500) host.clipped.bottom=500;
        }
    }
    return r ? host.clip_ok : LIB_WIN32_TRUE;
}
static lib_win32_bool LIB_WIN32_WINAPI get_client(lib_win32_hwnd w, lib_win32_rect *r)
{ (void)w; if (!host.client_ok) return LIB_WIN32_FALSE; lib_win32_rect_store(r, &host.client); return LIB_WIN32_TRUE; }
static lib_win32_bool LIB_WIN32_WINAPI to_screen(lib_win32_hwnd w, lib_win32_point *p)
{ (void)w; p->x+=host.origin.x; p->y+=host.origin.y; return LIB_WIN32_TRUE; }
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
    lib_win32_rect_store(&placement->rcNormalPosition, &host.client);
    return LIB_WIN32_TRUE;
}
static lib_win32_bool LIB_WIN32_WINAPI restore_placement(lib_win32_hwnd w, const lib_win32_window_placement *placement)
{
    (void)w;
    host.client = lib_win32_rect_value(&placement->rcNormalPosition);
    return LIB_WIN32_TRUE;
}

static lib_win32_bool LIB_WIN32_WINAPI is_zoomed(lib_win32_hwnd w)
{ (void)w; return host.native_zoomed; }
static lib_win32_bool LIB_WIN32_WINAPI is_iconic(lib_win32_hwnd w)
{ (void)w; return host.native_minimized; }
static lib_win32_bool LIB_WIN32_WINAPI is_arranged(lib_win32_hwnd w)
{ (void)w; return host.native_arranged; }
static lib_win32_farproc LIB_WIN32_WINAPI get_proc(lib_win32_hinstance module,
    lib_win32_lpcstr name)
{
    union { lib_win32_farproc address; lib_win32_is_window_arranged_proc call; } value;
    (void)module;
    if (lib_text_compare(name, "GetDpiForWindow") == 0) return LIB_NULL;
    lib_test_assert(lib_text_compare(name,"IsWindowArranged")==0);
    value.call = host.arranged_available ? is_arranged : LIB_NULL;
    return value.address;
}
static lib_win32_bool LIB_WIN32_WINAPI show_window(lib_win32_hwnd w,lib_i32 command)
{ (void)w; lib_test_assert(command==LIB_WIN32_SW_RESTORE); host.native_zoomed=host.native_arranged=LIB_FALSE; return LIB_WIN32_TRUE; }

static lib_u32 *shrink_on_resize;

static lib_win32_lresult LIB_WIN32_WINAPI default_message(lib_win32_hwnd w,
    lib_win32_uint message, lib_win32_wparam wp, lib_win32_lparam lp)
{ (void)w; (void)message; (void)wp; (void)lp; ++host.default_messages; return 0; }
static lib_win32_bool LIB_WIN32_WINAPI resize(lib_win32_hwnd w, lib_win32_hwnd after, lib_i32 x,lib_i32 y,lib_i32 cx,lib_i32 cy,lib_win32_uint f)
{
    (void)w;(void)after;(void)x;(void)y;(void)f;
    if (f & LIB_WIN32_SWP_FRAMECHANGED) {
        lib_test_assert(f & LIB_WIN32_SWP_NOACTIVATE);
        if (!(f & LIB_WIN32_SWP_NOSIZE)) {
            lib_test_assert(x == -1024 && y == 0);
            host.client=(lib_window_rect){ 0, 0, cx, cy };
        }
        lib_test_probe_resize();
        return host.resize_ok;
    }
    host.sized=(lib_window_rect){0,0,cx,cy};
    if (host.resize_ok && host.sizing_messages) {
        host.client=(lib_window_rect){0,0,cx-16,cy-39};
        if (host.client.right < host.minimum_client_width) host.client.right = host.minimum_client_width;
        lib_test_probe_resize();
        if (shrink_on_resize) *shrink_on_resize = 1;
    }
    return host.resize_ok;
}
static lib_win32_bool LIB_WIN32_WINAPI get_outer(lib_win32_hwnd w, lib_win32_rect *r)
{ (void)w; *r=(lib_win32_rect){0,0,host.client.right+16,host.client.bottom+39}; return LIB_WIN32_TRUE; }
static lib_win32_bool LIB_WIN32_WINAPI adjust_outer(lib_win32_rect *r, lib_win32_dword s,
    lib_win32_bool menu, lib_win32_dword ex)
{ (void)s;(void)menu;(void)ex;r->right+=16;r->bottom+=39;return LIB_WIN32_TRUE; }
static lib_win32_hmonitor LIB_WIN32_WINAPI monitor_for_window(lib_win32_hwnd w, lib_win32_dword flags)
{ (void)w;(void)flags;return (lib_win32_hmonitor)1; }
static lib_win32_bool LIB_WIN32_WINAPI get_monitor(lib_win32_hmonitor m, lib_win32_monitorinfo *info)
{ (void)m;info->rcMonitor=(lib_win32_rect){-1024,0,0,768};info->rcWork=(lib_win32_rect){0,0,600,500};return LIB_WIN32_TRUE; }
static lib_win32_wchar title_text[LIB_WINDOW_TITLE_CAPACITY];
static lib_u32 title_calls;
static lib_win32_bool LIB_WIN32_WINAPI capture_title(lib_win32_hwnd w,lib_win32_lpcwstr text)
{
    (void)w; ++title_calls;
    lib_size i=0u;
    do { title_text[i]=text[i]; } while(text[i++]!=0u && i<LIB_WINDOW_TITLE_CAPACITY);
    if(host.reenter_title) title_notification();
    return host.title_ok;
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
#include "lib/window/win32/mouse.c"
#include "lib/window/win32/geometry.c"
#include "lib/window/win32/presentation.c"
#define lib_allocate_zero(count, bytes) \
    (lifetime_fault == 9u ? LIB_NULL : lib_allocate_zero(count, bytes))
#include "lib/window/win32/component.c"
#undef lib_allocate_zero

static void notify_loss(void) { win32_window_proc((lib_win32_hwnd)1,LIB_WIN32_WM_CAPTURECHANGED,0,0); }

void lib_test_probe_resize(void)
{
    win32_window_proc((lib_win32_hwnd)1,LIB_WIN32_WM_SIZE,0,0);
    if (host.notify_during_size) {
        host.notify_during_size = LIB_FALSE;
        lib_test_assert(((lib_window *)context)->consuming);
        win32_window_proc((lib_win32_hwnd)1,WIN32_WINDOW_WAKE,0,0);
    }
}
void lib_test_probe_user_resize(void)
{
    lib_win32_rect outer = {0,0,host.client.right+16,host.client.bottom+39};
    win32_window_proc((lib_win32_hwnd)1,LIB_WIN32_WM_ENTERSIZEMOVE,0,0);
    win32_window_proc((lib_win32_hwnd)1,LIB_WIN32_WM_SIZING,LIB_WIN32_WMSZ_BOTTOMRIGHT,(lib_win32_lparam)&outer);
    lib_test_probe_resize();
    win32_window_proc((lib_win32_hwnd)1,LIB_WIN32_WM_EXITSIZEMOVE,0,0);
}
static void check_callback_contention(void)
{
    if (contend_on_callback) {
        lib_win32_mouse competitor = {0};
        lib_u32 before = host.clips;
        lib_test_assert(!registration_locked);
        lib_test_assert(lib_win32_mouse_capture(&competitor, (lib_win32_hwnd)2) == LIB_STATUS_INVALID_STATE);
        lib_test_assert(!competitor.captured && host.clips == before && raw_binding.hwndTarget == (lib_win32_hwnd)1);
    }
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
    win32_window_state *state = opaque;
    wait_idle_stop(state->stop);
    return 0;
}

void lib_test_probe_cleanup(void)
{
    static lib_win32_surface surface;
    lib_test_assert(!win32_window_ensure_surface((lib_win32_hwnd)1,&surface,8,8));
    lib_test_assert(!surface.width && !surface.height && !surface.dc && !surface.pixels);
    lib_test_assert(selections==1 && deleted_bitmaps==1 && deleted_dcs==1);
    selection_ok=1;
    lib_test_assert(win32_window_ensure_surface((lib_win32_hwnd)1,&surface,8,8));
    lib_test_assert(surface.width==8 && selections==2);
    win32_window_destroy_surface(&surface);
    lib_test_assert(selections==2 && deleted_bitmaps==2 && deleted_dcs==2);
    for (cleanup_fault = 1u; cleanup_fault <= 3u; ++cleanup_fault) {
        lib_window failed = { .surface.dc = (lib_win32_hdc)2,
            .surface.bitmap = (lib_win32_hbitmap)3, .surface.previous_bitmap = (lib_win32_hgdiobj)4,
            .transparent_cursor = (lib_win32_hcursor)5 };
        lib_u32 bitmaps = deleted_bitmaps, dcs = deleted_dcs;
        lib_test_assert(win32_window_destroy(&failed) == LIB_STATUS_IO_ERROR);
        lib_test_assert(deleted_dcs == dcs+1u && deleted_cursors == cleanup_fault);
        lib_test_assert(deleted_bitmaps == bitmaps+(cleanup_fault!=1u));
        lib_test_assert((failed.surface.dc != LIB_NULL) == (cleanup_fault==1u));
        lib_test_assert((failed.surface.bitmap != LIB_NULL) == (cleanup_fault!=3u));
        lib_test_assert((failed.transparent_cursor != LIB_NULL) == (cleanup_fault==3u));
    }
    cleanup_fault = 0u;
}

static lib_window native;

lib_window *lib_test_probe_attach(const lib_window_callbacks *callbacks, void *state)
{
    native = (lib_window){.callbacks = callbacks, .context = state, .window = (lib_win32_hwnd)1,
        .transparent_cursor = (lib_win32_hcursor)5};
    context = &native;
    return &native;
}

static void title_notification(void)
{
    host.reenter_title = 0;
    host.on_title(native.context);
}
void lib_test_probe_lifetime(lib_u32 fault)
{
    event_number = 0u;
    lifetime_fault = fault;
    if (fault && fault < 5u) lib_test_assert(lib_test_at_exit(unexpected_cleanup) == 0);
}
void lib_test_probe_title(void)
{
    lib_window title_context = { .window=(lib_win32_hwnd)1 };
    lib_test_assert(lib_window_title(&title_context,"\xe6\xb5\x8b\xf0\x9f\x8e\xb5"));
    lib_test_assert(title_calls==1u && title_text[0]==0x6d4bu && title_text[1]==0xd83cu &&
        title_text[2]==0xdfb5u && title_text[3]==0u);
    lib_test_assert(!lib_window_title(&title_context,"\xc0\xaf") && title_calls==1u);
}
void lib_test_probe_measure(lib_i32 width, lib_i32 height)
{
    native.geometry.client_width = width;
    native.geometry.client_height = height;
}
void lib_test_probe_frame(lib_u32 width, lib_u32 height)
{
    native.surface.width = width;
    native.surface.height = height;
}
void lib_test_probe_surface(lib_bool split)
{
    native.surface.dc = split ? (lib_win32_hdc)1 : (lib_win32_hdc)2;
    native.surface.pixels = host.surface_bits;
}
void lib_test_probe_reenter(lib_bool enable)
{ shrink_on_resize = enable ? &native.surface.width : LIB_NULL; }
lib_bool lib_test_probe_valid(void) { return native.surface.valid; }
void lib_test_probe_invalidate(void) { native.surface.valid = LIB_FALSE; }
lib_bool lib_test_probe_paint(void) { return win32_window_paint(&native, (lib_win32_hdc)1); }
lib_bool lib_test_probe_consuming(void) { return native.consuming; }
lib_bool lib_test_probe_no_border(void)
{ return (fullscreen_style & LIB_WIN32_WS_OVERLAPPEDWINDOW) == 0; }
lib_bool lib_test_probe_border(void)
{ return (fullscreen_style & LIB_WIN32_WS_OVERLAPPEDWINDOW) == LIB_WIN32_WS_OVERLAPPEDWINDOW; }
lib_bool lib_test_probe_hidden(void)
{ return owner == native.window && selected_cursor == native.transparent_cursor; }
lib_bool lib_test_probe_captured(void) { return native.mouse.captured; }
lib_u32 lib_test_probe_owner(void)
{ return !owner ? 0u : owner == native.window ? 1u : 2u; }
void lib_test_probe_set_owner(lib_u32 id) { owner = (lib_win32_hwnd)(lib_size)id; }
void lib_test_probe_force_capture(void)
{ native.mouse.captured = LIB_TRUE; native.mouse.window = owner = native.window; }
lib_bool lib_test_probe_bound(void)
{
    if (!raw_binding.usUsage) return LIB_FALSE;
    lib_test_assert(raw_registrations && raw_binding.hwndTarget == native.window);
    return LIB_TRUE;
}
lib_bool lib_test_probe_refresh(void) { return lib_win32_mouse_refresh_bounds(&native.mouse); }
void lib_test_probe_limits(void)
{
    lib_win32_hwnd w = native.window;
    lib_win32_minmaxinfo limits = {0};
    limits.ptMinTrackSize=(lib_win32_point){100,100};
    limits.ptMaxTrackSize=(lib_win32_point){600,500};
    limits.ptMaxSize=(lib_win32_point){600,500};
    win32_window_proc(w,LIB_WIN32_WM_GETMINMAXINFO,0,(lib_win32_lparam)&limits);
    lib_test_assert(limits.ptMaxTrackSize.x==LIB_INT32_MAX &&
        limits.ptMaxTrackSize.y==LIB_INT32_MAX);
    lib_test_assert(limits.ptMinTrackSize.x==100 && limits.ptMaxSize.x==600);
}
lib_bool lib_test_probe_size(lib_u32 edge, lib_window_rect *bounds)
{
    static const lib_win32_wparam directions[] = {
        LIB_WIN32_WMSZ_LEFT, LIB_WIN32_WMSZ_RIGHT, LIB_WIN32_WMSZ_TOP, LIB_WIN32_WMSZ_BOTTOM,
        LIB_WIN32_WMSZ_TOPLEFT, LIB_WIN32_WMSZ_TOPRIGHT, LIB_WIN32_WMSZ_BOTTOMLEFT, LIB_WIN32_WMSZ_BOTTOMRIGHT
    };
    lib_win32_rect r;
    lib_win32_rect_store(&r, bounds);
    lib_win32_wparam direction = edge <= LIB_WINDOW_EDGE_BOTTOMRIGHT ? directions[edge] : 9u;
    lib_win32_lresult result = win32_window_proc(native.window, LIB_WIN32_WM_SIZING, direction, (lib_win32_lparam)&r);
    *bounds = lib_win32_rect_value(&r);
    return !!result;
}
void lib_test_probe_packet(lib_u32 device, lib_test_coordinates kind, lib_i32 x, lib_i32 y)
{
    lib_win32_raw_input record = {0};
    record.header.dwType = LIB_WIN32_RIM_TYPEMOUSE;
    record.header.hDevice = (lib_win32_handle)(lib_uptr)device;
    if (kind != LIB_TEST_RELATIVE) record.data.mouse.usFlags = LIB_WIN32_MOUSE_MOVE_ABSOLUTE;
    if (kind == LIB_TEST_DESKTOP) record.data.mouse.usFlags |= LIB_WIN32_MOUSE_VIRTUAL_DESKTOP;
    record.data.mouse.lLastX = x;
    record.data.mouse.lLastY = y;
    win32_window_proc(native.window, LIB_WIN32_WM_INPUT, 0, (lib_win32_lparam)&record);
}
void lib_test_probe_legacy(void) { win32_window_proc(native.window, LIB_WIN32_WM_MOUSEMOVE, 0, lib_win32_make_lparam(32767,32767)); }
void lib_test_probe_timer(void) { win32_window_proc(native.window, LIB_WIN32_WM_TIMER, WIN32_WINDOW_CURSOR_TIMER, 0); }
void lib_test_probe_wake(void) { win32_window_proc(native.window, WIN32_WINDOW_WAKE, 0, 0); }
void lib_test_probe_move(void) { win32_window_proc(native.window, LIB_WIN32_WM_MOVE, 0, 0); }
void lib_test_probe_zoom(void) { win32_window_proc(native.window, LIB_WIN32_WM_NCLBUTTONDBLCLK, LIB_WIN32_HTCAPTION, 0); }
void lib_test_probe_maximize(void) { win32_window_proc(native.window, LIB_WIN32_WM_SYSCOMMAND, LIB_WIN32_SC_MAXIMIZE, 0); }
void lib_test_probe_drag(lib_bool start) { win32_window_proc(native.window, start ? LIB_WIN32_WM_ENTERSIZEMOVE : LIB_WIN32_WM_EXITSIZEMOVE, 0, 0); }
void lib_test_probe_loss(void) { win32_window_proc(native.window, LIB_WIN32_WM_CAPTURECHANGED, 0, (lib_win32_lparam)owner); }
void lib_test_probe_unfocus(lib_bool app) { win32_window_proc(native.window, app ? LIB_WIN32_WM_ACTIVATEAPP : LIB_WIN32_WM_KILLFOCUS, 0, 0); }
void lib_test_probe_wheel(lib_bool horizontal, lib_i32 delta)
{ win32_window_proc(native.window, horizontal ? LIB_WIN32_WM_MOUSEHWHEEL : LIB_WIN32_WM_MOUSEWHEEL, (lib_u32)delta << 16, 0); }
void lib_test_probe_button(lib_size i, lib_u32 action)
{
    const lib_win32_uint buttons[][4] = {
        {LIB_WIN32_WM_LBUTTONDOWN, LIB_WIN32_WM_LBUTTONUP, LIB_WIN32_WM_LBUTTONDBLCLK, 0},
        {LIB_WIN32_WM_RBUTTONDOWN, LIB_WIN32_WM_RBUTTONUP, LIB_WIN32_WM_RBUTTONDBLCLK, 0},
        {LIB_WIN32_WM_MBUTTONDOWN, LIB_WIN32_WM_MBUTTONUP, LIB_WIN32_WM_MBUTTONDBLCLK, 0},
        {LIB_WIN32_WM_XBUTTONDOWN, LIB_WIN32_WM_XBUTTONUP, LIB_WIN32_WM_XBUTTONDBLCLK, 1u << 16},
        {LIB_WIN32_WM_XBUTTONDOWN, LIB_WIN32_WM_XBUTTONUP, LIB_WIN32_WM_XBUTTONDBLCLK, 2u << 16}
    };
    win32_window_proc(native.window, buttons[i][action], buttons[i][3], 0);
}
void lib_test_probe_short_record(void)
{
    lib_win32_raw_input record = {0};
    raw_size = sizeof(lib_win32_raw_input_header);
    lib_test_assert(!lib_win32_mouse_move(&native.mouse, &native, (lib_win32_lparam)&record));
    raw_size = sizeof(lib_win32_raw_input);
}
void lib_test_probe_registration(void)
{
    lib_window *c = &native;
    /* Registration failures/foreign consumers are never stolen or hidden. */
    raw_query_ok=0;
    lib_test_assert(lib_win32_mouse_capture(&c->mouse,(lib_win32_hwnd)1)==LIB_STATUS_IO_ERROR && !c->mouse.captured);
    raw_query_ok=1;
    raw_binding=(lib_win32_raw_input_device){1,2,0,(lib_win32_hwnd)2};
    lib_u32 registrations_before=raw_registrations;
    lib_test_assert(lib_win32_mouse_capture(&c->mouse,(lib_win32_hwnd)1)==LIB_STATUS_INVALID_STATE);
    lib_test_assert(raw_binding.hwndTarget==(lib_win32_hwnd)2 && raw_registrations==registrations_before);
    raw_binding=(lib_win32_raw_input_device){0};
    raw_register_ok=0;
    lib_test_assert(lib_win32_mouse_capture(&c->mouse,(lib_win32_hwnd)1)==LIB_STATUS_IO_ERROR && !c->mouse.captured);
    raw_register_ok=1;
    lib_test_assert(lib_win32_mouse_capture(&c->mouse,(lib_win32_hwnd)1)==0);
    raw_binding.hwndTarget=(lib_win32_hwnd)2;
    lib_u32 removals_before=raw_removals;
    lib_test_assert(lib_win32_mouse_release(&c->mouse)==0);
    lib_test_assert(raw_binding.hwndTarget==(lib_win32_hwnd)2 && raw_removals==removals_before);
    raw_binding=(lib_win32_raw_input_device){0};
    lib_test_assert(lib_win32_mouse_capture(&c->mouse,(lib_win32_hwnd)1)==0);
    raw_remove_ok=0;
    lib_test_assert(lib_win32_mouse_release(&c->mouse)==LIB_STATUS_IO_ERROR && !c->mouse.captured);
    raw_remove_ok=1; raw_binding=(lib_win32_raw_input_device){0};
    /* Failed native activation must give back the reservation, without clipping. */
    for (lib_u32 i = 0u; i < 2u; ++i) {
        lib_u32 before_clips = host.clips;
        owner = focused = LIB_NULL;
        focus_ok = i != 0u; capture_ok = 0;
        lib_test_assert(lib_win32_mouse_capture(&c->mouse, (lib_win32_hwnd)1) == LIB_STATUS_INVALID_STATE);
        lib_test_assert(!c->mouse.captured && raw_binding.usUsage == 0u && host.clips == before_clips);
    }
    focus_ok = capture_ok = 1;
    /* Capture succeeded, but activation was lost before the final check. */
    lose_focus_on_capture = LIB_TRUE;
    for (lib_u32 i = 0u; i < 4u; ++i) {
        lib_u32 before_releases = host.releases, before_clips = host.clips;
        replace_capture = i == 1u;
        host.release_ok = i != 2u;
        raw_remove_ok = i != 3u;
        lib_test_assert(lib_win32_mouse_capture(&c->mouse, (lib_win32_hwnd)1) ==
            (i < 2u ? LIB_STATUS_INVALID_STATE : LIB_STATUS_IO_ERROR));
        lib_test_assert(!c->mouse.captured && host.clips == before_clips);
        lib_test_assert(host.releases == before_releases + (replace_capture ? 0u : 1u));
        lib_test_assert(owner == (replace_capture ? (lib_win32_hwnd)2 : LIB_NULL));
        lib_test_assert(raw_binding.usUsage == (raw_remove_ok ? 0u : 2u));
        raw_binding = (lib_win32_raw_input_device){0};
    }
    lose_focus_on_capture = replace_capture = LIB_FALSE;
    host.release_ok = raw_remove_ok = 1;
    clip_query_fails=LIB_TRUE;
    lib_test_assert(lib_win32_mouse_capture(&c->mouse,(lib_win32_hwnd)1)==LIB_STATUS_IO_ERROR);
    lib_test_assert(!c->mouse.captured && owner==LIB_NULL && raw_binding.usUsage==0u);
    clip_query_fails=LIB_FALSE;
    contend_on_callback = LIB_TRUE;
    lib_test_assert(lib_win32_mouse_capture(&c->mouse, (lib_win32_hwnd)1) == LIB_STATUS_OK);
    lib_test_assert(lib_win32_mouse_release(&c->mouse) == LIB_STATUS_OK);
    contend_on_callback = LIB_FALSE;
    check_competing_bindings();
}
