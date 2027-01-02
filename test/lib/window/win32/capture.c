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

lib_window_test_host_state lib_window_test_host = { .client={0,0,640,480}, .origin={100,200}, .arranged_available=LIB_TRUE,
    .release_ok=1,.clip_ok=1,.resize_ok=1,.title_ok=1,.client_ok=1,.timer_ok=1,.raw_read_ok=1 };

static lib_win32_dword LIB_WIN32_WINAPI lib_window_win32_test_idle_worker(void *opaque);
static lib_u32 lib_window_win32_test_event_number;
static lib_win32_handle lib_window_win32_test_create_start_event(lib_win32_security_attributes *security,
    lib_win32_bool manual, lib_win32_bool initial, const char *name)
{
    if (lib_fixtures_test_lifetime_fault == 6u + lib_window_win32_test_event_number++) return LIB_NULL;
    return lib_win32_create_event_a(security, manual, initial, name);
}
static lib_win32_handle LIB_WIN32_WINAPI lib_window_win32_test_create_idle_thread(lib_win32_security_attributes *security,
    lib_size stack, lib_win32_thread_start_routine entry, void *opaque, lib_win32_dword flags,
    lib_win32_dword *identity)
{
    (void)entry;
    if (lib_fixtures_test_lifetime_fault == 8u) return LIB_NULL;
    return lib_win32_create_thread(security, stack, lib_window_win32_test_idle_worker, opaque, flags, identity);
}
static lib_win32_dword LIB_WIN32_WINAPI lib_window_win32_test_startup_wait(lib_win32_dword count,
    const lib_win32_handle *handles, lib_win32_bool all, lib_win32_dword timeout)
{
    (void)count; (void)handles; (void)all; (void)timeout;
    return lib_fixtures_test_lifetime_fault >= 3u ? LIB_WIN32_WAIT_OBJECT_0 : LIB_WIN32_WAIT_FAILED;
}
static lib_win32_bool LIB_WIN32_WINAPI lib_window_win32_test_terminal_signal(lib_win32_handle event)
{
    if (lib_fixtures_test_lifetime_fault == 1u || lib_fixtures_test_lifetime_fault == 3u) return LIB_WIN32_FALSE;
    return lib_win32_set_event(event);
}
static lib_win32_dword LIB_WIN32_WINAPI lib_window_win32_test_terminal_wait(lib_win32_handle worker, lib_win32_dword timeout)
{
    if (lib_fixtures_test_lifetime_fault == 2u || lib_fixtures_test_lifetime_fault == 4u) return LIB_WIN32_WAIT_FAILED;
    return lib_win32_wait_for_single_object(worker, timeout);
}
static void lib_window_win32_test_wait_idle_stop(lib_win32_handle stop)
{
    lib_test_assert(lib_win32_wait_for_single_object(stop, LIB_WIN32_INFINITE) == LIB_WIN32_WAIT_OBJECT_0);
}
static lib_win32_bool LIB_WIN32_WINAPI lib_window_win32_test_close_worker_handle(lib_win32_handle handle)
{
    ++lib_window_test_host.closed_handles;
    lib_test_assert(lib_win32_close_handle(handle));
    return lib_fixtures_test_lifetime_fault == 5u ? LIB_WIN32_FALSE : LIB_WIN32_TRUE;
}
#undef lib_win32_create_event_a
#define lib_win32_create_event_a lib_window_win32_test_create_start_event
#undef lib_win32_create_thread
#define lib_win32_create_thread lib_window_win32_test_create_idle_thread
#undef lib_win32_wait_for_multiple_objects
#define lib_win32_wait_for_multiple_objects lib_window_win32_test_startup_wait
#undef lib_win32_set_event
#define lib_win32_set_event lib_window_win32_test_terminal_signal
#undef lib_win32_wait_for_single_object
#define lib_win32_wait_for_single_object lib_window_win32_test_terminal_wait
#undef lib_win32_close_handle
#define lib_win32_close_handle lib_window_win32_test_close_worker_handle

static lib_win32_hwnd lib_window_win32_test_owner, lib_window_win32_test_focused;

static lib_bool lib_window_win32_test_clip_query_fails;

static lib_win32_raw_input_device lib_window_win32_test_raw_binding;
static lib_u32 lib_window_win32_test_raw_registrations, lib_window_win32_test_raw_removals;
static lib_i32 lib_window_win32_test_raw_register_ok=1, lib_window_win32_test_raw_query_ok=1, lib_window_win32_test_raw_remove_ok=1;
static lib_win32_uint lib_window_win32_test_raw_size=sizeof(lib_win32_raw_input);
static lib_bool lib_window_win32_test_registration_locked;
static lib_base_sync_event *lib_window_win32_test_registration_entered, *lib_window_win32_test_registration_continue, *lib_window_win32_test_registration_attempt;
static void lib_window_win32_test_registration_lock(lib_win32_srwlock *lock)
{
    if (lib_window_win32_test_registration_attempt != LIB_NULL)
        lib_test_assert(lib_base_sync_event_signal(lib_window_win32_test_registration_attempt) == LIB_STATUS_OK);
    lib_win32_acquire_srwlock_exclusive(lock);
    lib_window_win32_test_registration_locked = LIB_TRUE;
}
static void lib_window_win32_test_registration_unlock(lib_win32_srwlock *lock)
{
    lib_window_win32_test_registration_locked = LIB_FALSE;
    lib_win32_release_srwlock_exclusive(lock);
}
static lib_win32_uint LIB_WIN32_WINAPI lib_window_win32_test_query_raw(lib_win32_raw_input_device *d,lib_win32_uint *count,lib_win32_uint size)
{
    lib_test_assert(lib_window_win32_test_registration_locked);
    lib_test_assert(size==sizeof(*d));
    if (!lib_window_win32_test_raw_query_ok) return (lib_win32_uint)-1;
    lib_win32_uint needed=lib_window_win32_test_raw_binding.usUsage ? 1u : 0u;
    if (!d) { *count=needed; return 0; }
    lib_test_assert(*count>=needed);
    if (needed) *d=lib_window_win32_test_raw_binding;
    return needed;
}
static lib_win32_bool LIB_WIN32_WINAPI lib_window_win32_test_register_raw(const lib_win32_raw_input_device *d,lib_win32_uint count,lib_win32_uint size)
{
    lib_test_assert(lib_window_win32_test_registration_locked);
    lib_test_assert(count==1 && size==sizeof(*d) && d->usUsagePage==1 && d->usUsage==2);
    if (d->dwFlags==LIB_WIN32_RIDEV_REMOVE) {
        lib_test_assert(!d->hwndTarget); ++lib_window_win32_test_raw_removals;
        if (!lib_window_win32_test_raw_remove_ok) return LIB_WIN32_FALSE;
        lib_window_win32_test_raw_binding=(lib_win32_raw_input_device){0};
    } else {
        lib_test_assert(d->dwFlags==0 && d->hwndTarget==(lib_win32_hwnd)1); ++lib_window_win32_test_raw_registrations;
        if (!lib_window_win32_test_raw_register_ok) return LIB_WIN32_FALSE;
        if (lib_window_win32_test_registration_entered != LIB_NULL) {
            lib_test_assert(lib_base_sync_event_signal(lib_window_win32_test_registration_entered) == LIB_STATUS_OK);
            lib_test_assert(lib_base_sync_event_wait(lib_window_win32_test_registration_continue, 5000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
        }
        lib_window_win32_test_raw_binding=*d;
    }
    return LIB_WIN32_TRUE;
}
static lib_win32_uint LIB_WIN32_WINAPI lib_window_win32_test_read_raw(lib_win32_hraw_input h,lib_win32_uint command,lib_win32_lpvoid data,lib_win32_uint *size,lib_win32_uint header)
{
    lib_test_assert(h != LIB_NULL && command==LIB_WIN32_RID_INPUT && *size==sizeof(lib_win32_raw_input));
    lib_test_assert(header==sizeof(lib_win32_raw_input_header)); ++lib_window_test_host.raw_reads;
    if (!lib_window_test_host.raw_read_ok) return (lib_win32_uint)-1;
    *(lib_win32_raw_input *)data=*(lib_win32_raw_input *)h; return lib_window_win32_test_raw_size;
}
static lib_i32 LIB_WIN32_WINAPI lib_window_win32_test_metrics(lib_i32 index)
{
    lib_test_assert(index==LIB_WIN32_SM_CXSCREEN || index==LIB_WIN32_SM_CYSCREEN ||
        index==LIB_WIN32_SM_CXVIRTUALSCREEN || index==LIB_WIN32_SM_CYVIRTUALSCREEN);
    return index==LIB_WIN32_SM_CXSCREEN || index==LIB_WIN32_SM_CXVIRTUALSCREEN ? lib_window_test_host.desktop.x : lib_window_test_host.desktop.y;
}
static lib_win32_bool LIB_WIN32_WINAPI lib_window_win32_test_get_clip(lib_win32_rect *r) { if(lib_window_win32_test_clip_query_fails) return LIB_WIN32_FALSE; lib_window_win32_rect_store(r, &lib_window_test_host.clipped); return LIB_WIN32_TRUE; }

static lib_i32 lib_window_win32_test_focus_ok=1, lib_window_win32_test_capture_ok=1;
static lib_bool lib_window_win32_test_lose_focus_on_capture, lib_window_win32_test_replace_capture;

static lib_win32_uint_ptr LIB_WIN32_WINAPI lib_window_win32_test_start_timer(lib_win32_hwnd w,lib_win32_uint_ptr id,lib_win32_uint ms,lib_win32_timer_proc fn)
{
    (void)w;
    lib_test_assert(id == 1 && !fn);
    if (lib_window_test_host.timer_starts && ms != lib_window_test_host.timer_interval)
        lib_window_test_host.timer_changed = LIB_TRUE;
    lib_window_test_host.timer_interval = ms;
    ++lib_window_test_host.timer_starts;
    return lib_window_test_host.timer_ok ? id : 0;
}
static lib_win32_bool LIB_WIN32_WINAPI lib_window_win32_test_stop_timer(lib_win32_hwnd w,lib_win32_uint_ptr id)
{ (void)w; lib_test_assert(id==1); ++lib_window_test_host.timer_stops; return lib_window_test_host.timer_ok; }
static lib_i32 lib_window_win32_test_selection_ok = 1;
static lib_u32 lib_window_win32_test_cleanup_fault, lib_window_win32_test_deleted_cursors;
static lib_u32 lib_window_win32_test_selections, lib_window_win32_test_deleted_bitmaps, lib_window_win32_test_deleted_dcs;

static lib_win32_bool LIB_WIN32_WINAPI lib_window_win32_test_paint_margin(lib_win32_hdc dc, lib_i32 x, lib_i32 y,
    lib_i32 w, lib_i32 h, lib_win32_dword operation)
{
    lib_test_assert(operation == LIB_WIN32_BLACKNESS);
    lib_test_assert(w > 0 && h > 0);
    if (dc == (lib_win32_hdc)2)
        lib_test_assert(x == 0 && y == 0 && w == 640 && h == 480);
    else lib_test_assert(x + w <= lib_window_test_host.paint_x || x >= lib_window_test_host.paint_x + 8 ||
        y + h <= lib_window_test_host.paint_y || y >= lib_window_test_host.paint_y + 16);
    ++lib_window_test_host.margins;
    return !lib_window_test_host.fail_margin;
}
static lib_win32_bool LIB_WIN32_WINAPI lib_window_win32_test_paint_body(lib_win32_hdc dc, lib_i32 x, lib_i32 y,
    lib_i32 w, lib_i32 h, lib_win32_hdc source, lib_i32 sx, lib_i32 sy,
    lib_i32 sw, lib_i32 sh, lib_win32_dword operation)
{
    (void)dc; (void)source; (void)sx; (void)sy; (void)sw; (void)sh; (void)operation;
    lib_test_assert(x == lib_window_test_host.paint_x && y == lib_window_test_host.paint_y && w == 8 && h == 16);
    lib_memory_set(lib_window_test_host.painted, 0, sizeof(lib_window_test_host.painted));
    return LIB_WIN32_TRUE;
}
static lib_win32_bool LIB_WIN32_WINAPI lib_window_win32_test_paint_cursor(lib_win32_hdc dc, const lib_win32_rect *r)
{
    (void)dc;
    lib_test_assert(r->left >= lib_window_test_host.paint_x && r->right <= lib_window_test_host.paint_x + 8 &&
        r->top >= lib_window_test_host.paint_y && r->bottom <= lib_window_test_host.paint_y + 16);
    for (lib_i32 y = r->top; y < r->bottom; ++y)
        for (lib_i32 x = r->left; x < r->right; ++x) lib_window_test_host.painted[(y - lib_window_test_host.paint_y) * 8 + x - lib_window_test_host.paint_x] ^= 1u;
    return LIB_WIN32_TRUE;
}
static lib_win32_hdc LIB_WIN32_WINAPI lib_window_win32_test_surface_dc(lib_win32_hwnd w) { (void)w; return (lib_win32_hdc)1; }
static lib_win32_hdc LIB_WIN32_WINAPI lib_window_win32_test_compatible_dc(lib_win32_hdc d) { (void)d; return (lib_win32_hdc)2; }
static lib_win32_hbitmap LIB_WIN32_WINAPI lib_window_win32_test_bitmap(lib_win32_hdc d,const lib_win32_bitmapinfo *i,lib_win32_uint u,void **p,lib_win32_handle s,lib_win32_dword o)
{ (void)d;(void)i;(void)u;(void)s;(void)o;*p=lib_window_test_host.surface_bits;return (lib_win32_hbitmap)3; }
static lib_i32 LIB_WIN32_WINAPI lib_window_win32_test_release_dc(lib_win32_hwnd w,lib_win32_hdc d) { (void)w;(void)d;return 1; }
static lib_win32_hgdiobj LIB_WIN32_WINAPI lib_window_win32_test_select_bitmap(lib_win32_hdc d,lib_win32_hgdiobj o)
{ (void)d;lib_test_assert(o==(lib_win32_hgdiobj)3 || o==(lib_win32_hgdiobj)4);++lib_window_win32_test_selections;return lib_window_win32_test_selection_ok ? (lib_win32_hgdiobj)4 : LIB_NULL; }
static lib_win32_bool LIB_WIN32_WINAPI lib_window_win32_test_delete_bitmap(lib_win32_hgdiobj o) { lib_test_assert(o==(lib_win32_hgdiobj)3);++lib_window_win32_test_deleted_bitmaps;return lib_window_win32_test_cleanup_fault!=2u; }
static lib_win32_bool LIB_WIN32_WINAPI lib_window_win32_test_delete_dc(lib_win32_hdc d) { lib_test_assert(d==(lib_win32_hdc)2);++lib_window_win32_test_deleted_dcs;return lib_window_win32_test_cleanup_fault!=1u; }
static lib_win32_bool LIB_WIN32_WINAPI lib_window_win32_test_delete_cursor(lib_win32_hcursor c) { lib_test_assert(c==(lib_win32_hcursor)5);++lib_window_win32_test_deleted_cursors;return lib_window_win32_test_cleanup_fault!=3u; }
static lib_win32_dword LIB_WIN32_WINAPI lib_window_win32_test_clock_tick(void) { return lib_window_test_host.ticks; }

static lib_win32_bool LIB_WIN32_WINAPI lib_window_win32_test_invalidate(lib_win32_hwnd w,const lib_win32_rect *r,lib_win32_bool erase)
{ (void)w;lib_test_assert(!erase);++lib_window_test_host.invalidations;lib_window_test_host.previous_invalidated=lib_window_test_host.invalidated;if(r)lib_window_test_host.invalidated = lib_window_win32_rect_value(r);else ++lib_window_test_host.full_invalidations;return LIB_WIN32_TRUE; }
static void *lib_window_win32_test_context;
static void lib_window_win32_test_notify_loss(void);
static lib_bool lib_window_win32_test_contend_on_callback;
static void lib_window_win32_test_check_callback_contention(void);

static void lib_window_win32_test_title_notification(void);
static lib_win32_hwnd LIB_WIN32_WINAPI lib_window_win32_test_get_capture(void) { return lib_window_win32_test_owner; }
static lib_win32_hwnd LIB_WIN32_WINAPI lib_window_win32_test_set_capture(lib_win32_hwnd w)
{
    lib_win32_hwnd old=lib_window_win32_test_owner;
    if(lib_window_win32_test_capture_ok)lib_window_win32_test_owner=w;
    if(lib_window_win32_test_lose_focus_on_capture)lib_window_win32_test_focused=LIB_NULL;
    if(lib_window_win32_test_replace_capture)lib_window_win32_test_owner=(lib_win32_hwnd)2;
    return old;
}
static lib_win32_bool LIB_WIN32_WINAPI lib_window_win32_test_release_capture(void)
{ ++lib_window_test_host.releases; lib_window_win32_test_owner=LIB_NULL; lib_window_win32_test_check_callback_contention(); lib_window_win32_test_notify_loss(); return lib_window_test_host.release_ok; }
static lib_win32_hwnd LIB_WIN32_WINAPI lib_window_win32_test_set_focus(lib_win32_hwnd w) { ++lib_window_test_host.focus_requests; lib_window_win32_test_check_callback_contention(); if(lib_window_win32_test_focus_ok)lib_window_win32_test_focused=w; return w; }
static lib_win32_bool LIB_WIN32_WINAPI lib_window_win32_test_foreground(lib_win32_hwnd w) { (void)w; ++lib_window_test_host.foreground_requests; return LIB_WIN32_TRUE; }
static lib_win32_hwnd LIB_WIN32_WINAPI lib_window_win32_test_get_focus(void) { return lib_window_win32_test_focused; }
static lib_win32_bool LIB_WIN32_WINAPI lib_window_win32_test_clip(const lib_win32_rect *r)
{
    ++lib_window_test_host.clips;
    if (r) {
        lib_window_test_host.clipped = lib_window_win32_rect_value(r);
        if (lib_window_test_host.clip_to_desktop) {
            if (lib_window_test_host.clipped.left < 0) lib_window_test_host.clipped.left=0;
            if (lib_window_test_host.clipped.top < 0) lib_window_test_host.clipped.top=0;
            if (lib_window_test_host.clipped.right > 600) lib_window_test_host.clipped.right=600;
            if (lib_window_test_host.clipped.bottom > 500) lib_window_test_host.clipped.bottom=500;
        }
    }
    return r ? lib_window_test_host.clip_ok : LIB_WIN32_TRUE;
}
static lib_win32_bool LIB_WIN32_WINAPI lib_window_win32_test_get_client(lib_win32_hwnd w, lib_win32_rect *r)
{ (void)w; if (!lib_window_test_host.client_ok) return LIB_WIN32_FALSE; lib_window_win32_rect_store(r, &lib_window_test_host.client); return LIB_WIN32_TRUE; }
static lib_win32_bool LIB_WIN32_WINAPI lib_window_win32_test_to_screen(lib_win32_hwnd w, lib_win32_point *p)
{ (void)w; p->x+=lib_window_test_host.origin.x; p->y+=lib_window_test_host.origin.y; return LIB_WIN32_TRUE; }
static lib_win32_hcursor lib_window_win32_test_selected_cursor;
static lib_win32_hcursor LIB_WIN32_WINAPI lib_window_win32_test_cursor(lib_win32_hcursor c) { lib_window_win32_test_selected_cursor = c; return c; }
static lib_win32_long_ptr LIB_WIN32_WINAPI lib_window_win32_test_get_context(lib_win32_hwnd w, lib_i32 index)
{ (void)w; return index==LIB_WIN32_GWLP_USERDATA ? (lib_win32_long_ptr)lib_window_win32_test_context : 0; }
static lib_win32_long_ptr lib_window_win32_test_fullscreen_style;
static lib_win32_long_ptr LIB_WIN32_WINAPI lib_window_win32_test_change_style(lib_win32_hwnd w,
    lib_i32 index, lib_win32_long_ptr style)
{
    (void)w;
    lib_test_assert(index == LIB_WIN32_GWL_STYLE);
    lib_window_win32_test_fullscreen_style = style;
    return 1;
}
static lib_win32_bool LIB_WIN32_WINAPI lib_window_win32_test_save_placement(lib_win32_hwnd w, lib_win32_window_placement *placement)
{
    (void)w;
    lib_test_assert(placement->length == sizeof(*placement));
    lib_window_win32_rect_store(&placement->rcNormalPosition, &lib_window_test_host.client);
    return LIB_WIN32_TRUE;
}
static lib_win32_bool LIB_WIN32_WINAPI lib_window_win32_test_restore_placement(lib_win32_hwnd w, const lib_win32_window_placement *placement)
{
    (void)w;
    lib_test_assert(placement->showCmd != LIB_WIN32_SW_HIDE);
    lib_window_test_host.client = lib_window_win32_rect_value(&placement->rcNormalPosition);
    return LIB_WIN32_TRUE;
}

static lib_win32_bool LIB_WIN32_WINAPI lib_window_win32_test_is_zoomed(lib_win32_hwnd w)
{ (void)w; return lib_window_test_host.native_zoomed; }
static lib_win32_bool LIB_WIN32_WINAPI lib_window_win32_test_is_iconic(lib_win32_hwnd w)
{ (void)w; return lib_window_test_host.native_minimized; }
static lib_win32_bool LIB_WIN32_WINAPI lib_window_win32_test_is_arranged(lib_win32_hwnd w)
{ (void)w; return lib_window_test_host.native_arranged; }
static lib_win32_farproc LIB_WIN32_WINAPI lib_window_win32_test_get_proc(lib_win32_hinstance module,
    lib_win32_lpcstr name)
{
    union { lib_win32_farproc address; lib_win32_is_window_arranged_proc call; } value;
    (void)module;
    if (lib_text_compare(name, "GetDpiForWindow") == 0) return LIB_NULL;
    lib_test_assert(lib_text_compare(name,"IsWindowArranged")==0);
    value.call = lib_window_test_host.arranged_available ? lib_window_win32_test_is_arranged : LIB_NULL;
    return value.address;
}
static lib_win32_bool LIB_WIN32_WINAPI lib_window_win32_test_show_window(lib_win32_hwnd w,lib_i32 command)
{ (void)w; lib_test_assert(command==LIB_WIN32_SW_RESTORE); lib_window_test_host.native_zoomed=lib_window_test_host.native_arranged=LIB_FALSE; return LIB_WIN32_TRUE; }

static lib_u32 *lib_window_win32_test_shrink_on_resize;

static lib_win32_lresult LIB_WIN32_WINAPI lib_window_win32_test_default_message(lib_win32_hwnd w,
    lib_win32_uint message, lib_win32_wparam wp, lib_win32_lparam lp)
{ (void)w; (void)message; (void)wp; (void)lp; ++lib_window_test_host.default_messages; return 0; }
static lib_win32_bool LIB_WIN32_WINAPI lib_window_win32_test_resize(lib_win32_hwnd w, lib_win32_hwnd after, lib_i32 x,lib_i32 y,lib_i32 cx,lib_i32 cy,lib_win32_uint f)
{
    (void)w;(void)after;(void)x;(void)y;(void)f;
    if (f & LIB_WIN32_SWP_FRAMECHANGED) {
        lib_test_assert(f & LIB_WIN32_SWP_NOACTIVATE);
        if (!(f & LIB_WIN32_SWP_NOSIZE)) {
            lib_test_assert(x == -1024 && y == 0);
            lib_window_test_host.client=(lib_window_rect){ 0, 0, cx, cy };
        }
        lib_window_test_probe_resize();
        return lib_window_test_host.resize_ok;
    }
    lib_window_test_host.sized=(lib_window_rect){0,0,cx,cy};
    if (lib_window_test_host.resize_ok && lib_window_test_host.sizing_messages) {
        lib_window_test_host.client=(lib_window_rect){0,0,cx-16,cy-39};
        if (lib_window_test_host.client.right < lib_window_test_host.minimum_client_width) lib_window_test_host.client.right = lib_window_test_host.minimum_client_width;
        lib_window_test_probe_resize();
        if (lib_window_win32_test_shrink_on_resize) *lib_window_win32_test_shrink_on_resize = 1;
    }
    return lib_window_test_host.resize_ok;
}
static lib_win32_bool LIB_WIN32_WINAPI lib_window_win32_test_get_outer(lib_win32_hwnd w, lib_win32_rect *r)
{ (void)w; *r=(lib_win32_rect){0,0,lib_window_test_host.client.right+16,lib_window_test_host.client.bottom+39}; return LIB_WIN32_TRUE; }
static lib_win32_bool LIB_WIN32_WINAPI lib_window_win32_test_adjust_outer(lib_win32_rect *r, lib_win32_dword s,
    lib_win32_bool menu, lib_win32_dword ex)
{ (void)s;(void)menu;(void)ex;r->right+=16;r->bottom+=39;return LIB_WIN32_TRUE; }
static lib_win32_hmonitor LIB_WIN32_WINAPI lib_window_win32_test_monitor_for_window(lib_win32_hwnd w, lib_win32_dword flags)
{ (void)w;(void)flags;return (lib_win32_hmonitor)1; }
static lib_win32_bool LIB_WIN32_WINAPI lib_window_win32_test_get_monitor(lib_win32_hmonitor m, lib_win32_monitorinfo *info)
{ (void)m;info->rcMonitor=(lib_win32_rect){-1024,0,0,768};info->rcWork=(lib_win32_rect){0,0,600,500};return LIB_WIN32_TRUE; }
static lib_win32_wchar lib_window_win32_test_title_text[LIB_WINDOW_TITLE_CAPACITY];
static lib_u32 lib_window_win32_test_title_calls;
static lib_win32_bool LIB_WIN32_WINAPI lib_window_win32_test_capture_title(lib_win32_hwnd w,lib_win32_lpcwstr text)
{
    (void)w; ++lib_window_win32_test_title_calls;
    lib_size i=0u;
    do { lib_window_win32_test_title_text[i]=text[i]; } while(text[i++]!=0u && i<LIB_WINDOW_TITLE_CAPACITY);
    if(lib_window_test_host.reenter_title) lib_window_win32_test_title_notification();
    return lib_window_test_host.title_ok;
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
#define lib_win32_set_window_long_ptr_a lib_window_win32_test_change_style
#undef lib_win32_get_window_placement
#define lib_win32_get_window_placement lib_window_win32_test_save_placement
#undef lib_win32_set_window_placement
#define lib_win32_set_window_placement lib_window_win32_test_restore_placement
#undef lib_win32_get_window_long_ptr_a
#undef lib_win32_set_window_pos
#undef lib_win32_set_window_text_w
#define lib_win32_get_capture lib_window_win32_test_get_capture
#define lib_win32_set_capture lib_window_win32_test_set_capture
#define lib_win32_release_capture lib_window_win32_test_release_capture
#define lib_win32_set_focus lib_window_win32_test_set_focus
#define lib_win32_set_foreground_window lib_window_win32_test_foreground
#define lib_win32_get_focus lib_window_win32_test_get_focus
#define lib_win32_clip_cursor lib_window_win32_test_clip
#undef lib_win32_get_clip_cursor
#define lib_win32_get_clip_cursor lib_window_win32_test_get_clip
#define lib_win32_get_client_rect lib_window_win32_test_get_client
#define lib_win32_client_to_screen lib_window_win32_test_to_screen
#define lib_win32_set_cursor lib_window_win32_test_cursor
#define lib_win32_get_window_long_ptr_a lib_window_win32_test_get_context
#define lib_win32_set_window_pos lib_window_win32_test_resize
#undef lib_win32_def_window_proc_w
#define lib_win32_def_window_proc_w lib_window_win32_test_default_message
#undef lib_win32_is_zoomed
#define lib_win32_is_zoomed lib_window_win32_test_is_zoomed
#undef lib_win32_is_iconic
#define lib_win32_is_iconic lib_window_win32_test_is_iconic
#undef lib_win32_get_proc_address
#define lib_win32_get_proc_address lib_window_win32_test_get_proc
#undef lib_win32_show_window
#define lib_win32_show_window lib_window_win32_test_show_window
#undef lib_win32_get_window_rect
#define lib_win32_get_window_rect lib_window_win32_test_get_outer
#undef lib_win32_system_parameters_info_w
#define lib_win32_system_parameters_info_w(action,n,out,flags) \
    (*(out) = (lib_win32_rect){-800, 20, 0, 620}, LIB_WIN32_TRUE)
#undef lib_win32_adjust_window_rect_ex
#define lib_win32_adjust_window_rect_ex lib_window_win32_test_adjust_outer
#undef lib_win32_monitor_from_window
#define lib_win32_monitor_from_window lib_window_win32_test_monitor_for_window
#undef lib_win32_get_monitor_info_a
#define lib_win32_get_monitor_info_a lib_window_win32_test_get_monitor
#define lib_win32_set_window_text_w lib_window_win32_test_capture_title
#undef lib_win32_get_tick_count
#define lib_win32_get_tick_count lib_window_win32_test_clock_tick
#undef lib_win32_set_timer
#undef lib_win32_kill_timer
#define lib_win32_set_timer lib_window_win32_test_start_timer
#define lib_win32_kill_timer lib_window_win32_test_stop_timer
#undef lib_win32_invalidate_rect
#define lib_win32_invalidate_rect lib_window_win32_test_invalidate
#undef lib_win32_get_dc
#undef lib_win32_create_compatible_dc
#undef lib_win32_create_dibsection
#undef lib_win32_release_dc
#undef lib_win32_select_object
#undef lib_win32_delete_object
#undef lib_win32_delete_dc
#define lib_win32_get_dc lib_window_win32_test_surface_dc
#define lib_win32_create_compatible_dc lib_window_win32_test_compatible_dc
#define lib_win32_create_dibsection lib_window_win32_test_bitmap
#define lib_win32_release_dc lib_window_win32_test_release_dc
#define lib_win32_select_object lib_window_win32_test_select_bitmap
#define lib_win32_delete_object lib_window_win32_test_delete_bitmap
#define lib_win32_delete_dc lib_window_win32_test_delete_dc
#undef lib_win32_destroy_cursor
#define lib_win32_destroy_cursor lib_window_win32_test_delete_cursor
#undef lib_win32_register_raw_input_devices
#undef lib_win32_get_raw_input_data
#define lib_win32_register_raw_input_devices lib_window_win32_test_register_raw
#define lib_win32_get_raw_input_data lib_window_win32_test_read_raw
#undef lib_win32_get_registered_raw_input_devices
#define lib_win32_get_registered_raw_input_devices lib_window_win32_test_query_raw
#undef lib_win32_get_system_metrics
#define lib_win32_get_system_metrics lib_window_win32_test_metrics
#undef lib_win32_pat_blt
#define lib_win32_pat_blt lib_window_win32_test_paint_margin
#undef lib_win32_stretch_blt
#define lib_win32_stretch_blt lib_window_win32_test_paint_body
#undef lib_win32_invert_rect
#define lib_win32_invert_rect lib_window_win32_test_paint_cursor
#undef lib_win32_acquire_srwlock_exclusive
#undef lib_win32_release_srwlock_exclusive
#define lib_win32_acquire_srwlock_exclusive lib_window_win32_test_registration_lock
#define lib_win32_release_srwlock_exclusive lib_window_win32_test_registration_unlock
#include "lib/window/win32/mouse.c"
#include "lib/window/win32/geometry.c"
#include "lib/window/win32/presentation.c"
#include "../../types/allocation_interface.h"
#include "lib/window/win32/component.c"
#undef lib_allocate_zero
#undef lib_allocate
#undef lib_reallocate
#undef lib_release

static void lib_window_win32_test_notify_loss(void) { lib_window_win32_proc((lib_win32_hwnd)1,LIB_WIN32_WM_CAPTURECHANGED,0,0); }

void lib_window_test_probe_resize(void)
{
    lib_window_win32_proc((lib_win32_hwnd)1,LIB_WIN32_WM_SIZE,0,0);
    if (lib_window_test_host.notify_during_size) {
        lib_window_test_host.notify_during_size = LIB_FALSE;
        lib_test_assert(((lib_window *)lib_window_win32_test_context)->consuming);
        lib_window_win32_proc((lib_win32_hwnd)1,LIB_WINDOW_WIN32_WAKE,0,0);
    }
}
void lib_window_test_probe_user_resize(void)
{
    lib_win32_rect outer = {0,0,lib_window_test_host.client.right+16,lib_window_test_host.client.bottom+39};
    lib_window_win32_proc((lib_win32_hwnd)1,LIB_WIN32_WM_ENTERSIZEMOVE,0,0);
    lib_window_win32_proc((lib_win32_hwnd)1,LIB_WIN32_WM_SIZING,LIB_WIN32_WMSZ_BOTTOMRIGHT,(lib_win32_lparam)&outer);
    lib_window_test_probe_resize();
    lib_window_win32_proc((lib_win32_hwnd)1,LIB_WIN32_WM_EXITSIZEMOVE,0,0);
}
static void lib_window_win32_test_check_callback_contention(void)
{
    if (lib_window_win32_test_contend_on_callback) {
        lib_window_win32_mouse competitor = {0};
        lib_u32 before = lib_window_test_host.clips;
        lib_test_assert(!lib_window_win32_test_registration_locked);
        lib_test_assert(lib_window_win32_mouse_capture(&competitor, (lib_win32_hwnd)2) == LIB_STATUS_INVALID_STATE);
        lib_test_assert(!competitor.captured && lib_window_test_host.clips == before && lib_window_win32_test_raw_binding.hwndTarget == (lib_win32_hwnd)1);
    }
}
typedef struct lib_window_win32_test_binding_attempt {
    lib_win32_hwnd window;
    lib_status result;
} lib_window_win32_test_binding_attempt;

static void lib_window_win32_test_try_binding(void *p, const lib_base_sync_task *task)
{
    lib_window_win32_test_binding_attempt *attempt = p;
    (void)task;
    attempt->result = lib_window_win32_mouse_bind(attempt->window, LIB_TRUE);
}

static void lib_window_win32_test_check_competing_bindings(void)
{
    lib_base_sync_task *first = LIB_NULL, *second = LIB_NULL;
    lib_window_win32_test_binding_attempt a = {(lib_win32_hwnd)1, LIB_STATUS_IO_ERROR};
    lib_window_win32_test_binding_attempt b = {(lib_win32_hwnd)2, LIB_STATUS_IO_ERROR};
    lib_u32 registrations = lib_window_win32_test_raw_registrations;
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_AUTO_RESET, &lib_window_win32_test_registration_entered) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_AUTO_RESET, &lib_window_win32_test_registration_continue) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_task_create(lib_window_win32_test_try_binding, &a, &first) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_wait(lib_window_win32_test_registration_entered, 5000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
    /* First query saw empty; keep its update pending while the second enters. */
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_AUTO_RESET, &lib_window_win32_test_registration_attempt) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_task_create(lib_window_win32_test_try_binding, &b, &second) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_wait(lib_window_win32_test_registration_attempt, 5000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(lib_base_sync_event_signal(lib_window_win32_test_registration_continue) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_task_destroy(first) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_task_destroy(second) == LIB_STATUS_OK);
    lib_test_assert(a.result == LIB_STATUS_OK && b.result == LIB_STATUS_INVALID_STATE);
    lib_test_assert(lib_window_win32_test_raw_registrations == registrations + 1u && lib_window_win32_test_raw_binding.hwndTarget == a.window);
    lib_test_assert(lib_window_win32_mouse_bind(b.window, LIB_FALSE) == LIB_STATUS_OK && lib_window_win32_test_raw_binding.hwndTarget == a.window);
    lib_test_assert(lib_window_win32_mouse_bind(a.window, LIB_FALSE) == LIB_STATUS_OK && lib_window_win32_test_raw_binding.usUsage == 0u);
    lib_base_sync_event_destroy(lib_window_win32_test_registration_entered);
    lib_base_sync_event_destroy(lib_window_win32_test_registration_continue);
    lib_base_sync_event_destroy(lib_window_win32_test_registration_attempt);
    lib_window_win32_test_registration_entered = lib_window_win32_test_registration_continue = lib_window_win32_test_registration_attempt = LIB_NULL;
}

static lib_win32_dword LIB_WIN32_WINAPI lib_window_win32_test_idle_worker(void *opaque)
{
    lib_window_win32_state *state = opaque;
    lib_window_win32_test_wait_idle_stop(state->stop);
    return 0;
}

static void lib_window_win32_test_cleanup(void)
{
    static lib_window_win32_surface surface;
    lib_window_win32_test_selection_ok = 0;
    lib_test_assert(!lib_window_win32_ensure_surface((lib_win32_hwnd)1,&surface,8,8));
    lib_test_assert(!surface.width && !surface.height && !surface.dc && !surface.pixels);
    lib_test_assert(lib_window_win32_test_selections==1 && lib_window_win32_test_deleted_bitmaps==1 && lib_window_win32_test_deleted_dcs==1);
    lib_window_win32_test_selection_ok=1;
    lib_test_assert(lib_window_win32_ensure_surface((lib_win32_hwnd)1,&surface,8,8));
    lib_test_assert(surface.width==8 && lib_window_win32_test_selections==2);
    lib_window_win32_destroy_surface(&surface);
    lib_test_assert(lib_window_win32_test_selections==2 && lib_window_win32_test_deleted_bitmaps==2 && lib_window_win32_test_deleted_dcs==2);
    for (lib_window_win32_test_cleanup_fault = 1u; lib_window_win32_test_cleanup_fault <= 3u; ++lib_window_win32_test_cleanup_fault) {
        lib_window failed = { .surface.dc = (lib_win32_hdc)2,
            .surface.bitmap = (lib_win32_hbitmap)3, .surface.previous_bitmap = (lib_win32_hgdiobj)4,
            .transparent_cursor = (lib_win32_hcursor)5 };
        lib_u32 bitmaps = lib_window_win32_test_deleted_bitmaps, dcs = lib_window_win32_test_deleted_dcs;
        lib_test_assert(lib_window_win32_destroy(&failed) == LIB_STATUS_IO_ERROR);
        lib_test_assert(lib_window_win32_test_deleted_dcs == dcs+1u && lib_window_win32_test_deleted_cursors == lib_window_win32_test_cleanup_fault);
        lib_test_assert(lib_window_win32_test_deleted_bitmaps == bitmaps+(lib_window_win32_test_cleanup_fault!=1u));
        lib_test_assert((failed.surface.dc != LIB_NULL) == (lib_window_win32_test_cleanup_fault==1u));
        lib_test_assert((failed.surface.bitmap != LIB_NULL) == (lib_window_win32_test_cleanup_fault!=3u));
        lib_test_assert((failed.transparent_cursor != LIB_NULL) == (lib_window_win32_test_cleanup_fault==3u));
    }
    lib_window_win32_test_cleanup_fault = 0u;
}

static lib_window lib_window_win32_test_native;

lib_window *lib_window_test_probe_attach(const lib_window_callbacks *callbacks, void *state)
{
    lib_window_win32_test_native = (lib_window){.callbacks = callbacks, .context = state, .window = (lib_win32_hwnd)1,
        .transparent_cursor = (lib_win32_hcursor)5};
    lib_window_win32_test_context = &lib_window_win32_test_native;
    return &lib_window_win32_test_native;
}

static void lib_window_win32_test_title_notification(void)
{
    lib_window_test_host.reenter_title = 0;
    lib_window_test_host.on_title(lib_window_win32_test_native.context);
}
void lib_window_test_probe_lifetime(lib_u32 fault)
{
    lib_window_win32_test_event_number = 0u;
    lib_fixtures_test_lifetime_fault = fault;
    lib_types_test_memory.fail = fault == 9u;
    if (fault && fault < 5u) lib_test_assert(lib_test_at_exit(lib_fixtures_test_unexpected_cleanup) == 0);
}
static void lib_window_win32_test_title(void)
{
    lib_window title_context = { .window=(lib_win32_hwnd)1 };
    lib_test_assert(lib_window_title(&title_context,"\xe6\xb5\x8b\xf0\x9f\x8e\xb5"));
    lib_test_assert(lib_window_win32_test_title_calls==1u && lib_window_win32_test_title_text[0]==0x6d4bu && lib_window_win32_test_title_text[1]==0xd83cu &&
        lib_window_win32_test_title_text[2]==0xdfb5u && lib_window_win32_test_title_text[3]==0u);
    lib_test_assert(!lib_window_title(&title_context,"\xc0\xaf") && lib_window_win32_test_title_calls==1u);
}
void lib_window_test_probe_measure(lib_i32 width, lib_i32 height)
{
    lib_window_win32_test_native.geometry.client_width = width;
    lib_window_win32_test_native.geometry.client_height = height;
}
void lib_window_test_probe_frame(lib_u32 width, lib_u32 height)
{
    lib_window_win32_test_native.surface.width = width;
    lib_window_win32_test_native.surface.height = height;
}
void lib_window_test_probe_surface(lib_bool split)
{
    lib_window_win32_test_native.surface.dc = split ? (lib_win32_hdc)1 : (lib_win32_hdc)2;
    lib_window_win32_test_native.surface.valid = split;
    lib_window_win32_test_native.surface.pixels = lib_window_test_host.surface_bits;
}
void lib_window_test_probe_reenter(lib_bool enable)
{ lib_window_win32_test_shrink_on_resize = enable ? &lib_window_win32_test_native.surface.width : LIB_NULL; }
lib_bool lib_window_test_probe_valid(void) { return lib_window_win32_test_native.surface.valid; }
void lib_window_test_probe_invalidate(void) { lib_window_win32_test_native.surface.valid = LIB_FALSE; }
lib_bool lib_window_test_probe_paint(void) { return lib_window_win32_paint(&lib_window_win32_test_native, (lib_win32_hdc)1); }
lib_bool lib_window_test_probe_consuming(void) { return lib_window_win32_test_native.consuming; }
lib_bool lib_window_test_probe_no_border(void)
{ return (lib_window_win32_test_fullscreen_style & LIB_WIN32_WS_OVERLAPPEDWINDOW) == 0; }
lib_bool lib_window_test_probe_border(void)
{ return (lib_window_win32_test_fullscreen_style & LIB_WIN32_WS_OVERLAPPEDWINDOW) == LIB_WIN32_WS_OVERLAPPEDWINDOW; }
lib_bool lib_window_test_probe_hidden(void)
{ return lib_window_win32_test_owner == lib_window_win32_test_native.window && lib_window_win32_test_selected_cursor == lib_window_win32_test_native.transparent_cursor; }
lib_bool lib_window_test_probe_captured(void) { return lib_window_win32_test_native.mouse.captured; }
lib_u32 lib_window_test_probe_owner(void)
{ return !lib_window_win32_test_owner ? 0u : lib_window_win32_test_owner == lib_window_win32_test_native.window ? 1u : 2u; }
void lib_window_test_probe_set_owner(lib_u32 id) { lib_window_win32_test_owner = (lib_win32_hwnd)(lib_size)id; }
void lib_window_test_probe_force_capture(void)
{ lib_window_win32_test_native.mouse.captured = LIB_TRUE; lib_window_win32_test_native.mouse.window = lib_window_win32_test_owner = lib_window_win32_test_native.window; }
lib_bool lib_window_test_probe_bound(void)
{
    if (!lib_window_win32_test_raw_binding.usUsage) return LIB_FALSE;
    lib_test_assert(lib_window_win32_test_raw_registrations && lib_window_win32_test_raw_binding.hwndTarget == lib_window_win32_test_native.window);
    return LIB_TRUE;
}
lib_bool lib_window_test_probe_refresh(void) { return lib_window_win32_mouse_refresh_bounds(&lib_window_win32_test_native.mouse); }
static void lib_window_win32_test_limits(void)
{
    lib_win32_hwnd w = lib_window_win32_test_native.window;
    lib_win32_minmaxinfo limits = {0};
    limits.ptMinTrackSize=(lib_win32_point){100,100};
    limits.ptMaxTrackSize=(lib_win32_point){600,500};
    limits.ptMaxSize=(lib_win32_point){600,500};
    lib_window_win32_proc(w,LIB_WIN32_WM_GETMINMAXINFO,0,(lib_win32_lparam)&limits);
    lib_test_assert(limits.ptMaxTrackSize.x==LIB_INT32_MAX &&
        limits.ptMaxTrackSize.y==LIB_INT32_MAX);
    lib_test_assert(limits.ptMinTrackSize.x==100 && limits.ptMaxSize.x==600);
}
lib_bool lib_window_test_probe_size(lib_u32 edge, lib_window_rect *bounds)
{
    static const lib_win32_wparam directions[] = {
        LIB_WIN32_WMSZ_LEFT, LIB_WIN32_WMSZ_RIGHT, LIB_WIN32_WMSZ_TOP, LIB_WIN32_WMSZ_BOTTOM,
        LIB_WIN32_WMSZ_TOPLEFT, LIB_WIN32_WMSZ_TOPRIGHT, LIB_WIN32_WMSZ_BOTTOMLEFT, LIB_WIN32_WMSZ_BOTTOMRIGHT
    };
    lib_win32_rect r;
    lib_window_win32_rect_store(&r, bounds);
    lib_win32_wparam direction = edge <= LIB_WINDOW_EDGE_BOTTOMRIGHT ? directions[edge] : 9u;
    lib_win32_lresult result = lib_window_win32_proc(lib_window_win32_test_native.window, LIB_WIN32_WM_SIZING, direction, (lib_win32_lparam)&r);
    *bounds = lib_window_win32_rect_value(&r);
    return !!result;
}
void lib_window_test_probe_packet(lib_u32 device, lib_window_test_coordinates kind, lib_i32 x, lib_i32 y)
{
    lib_win32_raw_input record = {0};
    record.header.dwType = LIB_WIN32_RIM_TYPEMOUSE;
    record.header.hDevice = (lib_win32_handle)(lib_uptr)device;
    if (kind != LIB_WINDOW_TEST_RELATIVE) record.data.mouse.usFlags = LIB_WIN32_MOUSE_MOVE_ABSOLUTE;
    if (kind == LIB_WINDOW_TEST_DESKTOP) record.data.mouse.usFlags |= LIB_WIN32_MOUSE_VIRTUAL_DESKTOP;
    record.data.mouse.lLastX = x;
    record.data.mouse.lLastY = y;
    lib_window_win32_proc(lib_window_win32_test_native.window, LIB_WIN32_WM_INPUT, 0, (lib_win32_lparam)&record);
}
void lib_window_test_probe_legacy(void) { lib_window_win32_proc(lib_window_win32_test_native.window, LIB_WIN32_WM_MOUSEMOVE, 0, lib_win32_make_lparam(32767,32767)); }
void lib_window_test_probe_timer(void) { lib_window_win32_proc(lib_window_win32_test_native.window, LIB_WIN32_WM_TIMER, LIB_WINDOW_WIN32_CURSOR_TIMER, 0); }
void lib_window_test_probe_wake(void) { lib_window_win32_proc(lib_window_win32_test_native.window, LIB_WINDOW_WIN32_WAKE, 0, 0); }
void lib_window_test_probe_move(void) { lib_window_win32_proc(lib_window_win32_test_native.window, LIB_WIN32_WM_MOVE, 0, 0); }
void lib_window_test_probe_zoom(void) { lib_window_win32_proc(lib_window_win32_test_native.window, LIB_WIN32_WM_NCLBUTTONDBLCLK, LIB_WIN32_HTCAPTION, 0); }
void lib_window_test_probe_maximize(void) { lib_window_win32_proc(lib_window_win32_test_native.window, LIB_WIN32_WM_SYSCOMMAND, LIB_WIN32_SC_MAXIMIZE, 0); }
void lib_window_test_probe_drag(lib_bool start) { lib_window_win32_proc(lib_window_win32_test_native.window, start ? LIB_WIN32_WM_ENTERSIZEMOVE : LIB_WIN32_WM_EXITSIZEMOVE, 0, 0); }
void lib_window_test_probe_loss(void) { lib_window_win32_proc(lib_window_win32_test_native.window, LIB_WIN32_WM_CAPTURECHANGED, 0, (lib_win32_lparam)lib_window_win32_test_owner); }
void lib_window_test_probe_unfocus(lib_bool app) { lib_window_win32_proc(lib_window_win32_test_native.window, app ? LIB_WIN32_WM_ACTIVATEAPP : LIB_WIN32_WM_KILLFOCUS, 0, 0); }
void lib_window_test_probe_wheel(lib_bool horizontal, lib_i32 delta)
{ lib_window_win32_proc(lib_window_win32_test_native.window, horizontal ? LIB_WIN32_WM_MOUSEHWHEEL : LIB_WIN32_WM_MOUSEWHEEL, (lib_u32)delta << 16, 0); }
void lib_window_test_probe_button(lib_size i, lib_u32 action)
{
    const lib_win32_uint buttons[][4] = {
        {LIB_WIN32_WM_LBUTTONDOWN, LIB_WIN32_WM_LBUTTONUP, LIB_WIN32_WM_LBUTTONDBLCLK, 0},
        {LIB_WIN32_WM_RBUTTONDOWN, LIB_WIN32_WM_RBUTTONUP, LIB_WIN32_WM_RBUTTONDBLCLK, 0},
        {LIB_WIN32_WM_MBUTTONDOWN, LIB_WIN32_WM_MBUTTONUP, LIB_WIN32_WM_MBUTTONDBLCLK, 0},
        {LIB_WIN32_WM_XBUTTONDOWN, LIB_WIN32_WM_XBUTTONUP, LIB_WIN32_WM_XBUTTONDBLCLK, 1u << 16},
        {LIB_WIN32_WM_XBUTTONDOWN, LIB_WIN32_WM_XBUTTONUP, LIB_WIN32_WM_XBUTTONDBLCLK, 2u << 16}
    };
    lib_window_win32_proc(lib_window_win32_test_native.window, buttons[i][action], buttons[i][3], 0);
}
static void lib_window_win32_test_short_record(void)
{
    lib_win32_raw_input record = {0};
    lib_window_win32_test_raw_size = sizeof(lib_win32_raw_input_header);
    lib_test_assert(!lib_window_win32_mouse_move(&lib_window_win32_test_native.mouse, &lib_window_win32_test_native, (lib_win32_lparam)&record));
    lib_window_win32_test_raw_size = sizeof(lib_win32_raw_input);
}
static void lib_window_win32_test_registration(void)
{
    lib_window *c = &lib_window_win32_test_native;
    /* Registration failures/foreign consumers are never stolen or hidden. */
    lib_window_win32_test_raw_query_ok=0;
    lib_test_assert(lib_window_win32_mouse_capture(&c->mouse,(lib_win32_hwnd)1)==LIB_STATUS_IO_ERROR && !c->mouse.captured);
    lib_window_win32_test_raw_query_ok=1;
    lib_window_win32_test_raw_binding=(lib_win32_raw_input_device){1,2,0,(lib_win32_hwnd)2};
    lib_u32 registrations_before=lib_window_win32_test_raw_registrations;
    lib_test_assert(lib_window_win32_mouse_capture(&c->mouse,(lib_win32_hwnd)1)==LIB_STATUS_INVALID_STATE);
    lib_test_assert(lib_window_win32_test_raw_binding.hwndTarget==(lib_win32_hwnd)2 && lib_window_win32_test_raw_registrations==registrations_before);
    lib_window_win32_test_raw_binding=(lib_win32_raw_input_device){0};
    lib_window_win32_test_raw_register_ok=0;
    lib_test_assert(lib_window_win32_mouse_capture(&c->mouse,(lib_win32_hwnd)1)==LIB_STATUS_IO_ERROR && !c->mouse.captured);
    lib_window_win32_test_raw_register_ok=1;
    lib_test_assert(lib_window_win32_mouse_capture(&c->mouse,(lib_win32_hwnd)1)==0);
    lib_window_win32_test_raw_binding.hwndTarget=(lib_win32_hwnd)2;
    lib_u32 removals_before=lib_window_win32_test_raw_removals;
    lib_test_assert(lib_window_win32_mouse_release(&c->mouse)==0);
    lib_test_assert(lib_window_win32_test_raw_binding.hwndTarget==(lib_win32_hwnd)2 && lib_window_win32_test_raw_removals==removals_before);
    lib_window_win32_test_raw_binding=(lib_win32_raw_input_device){0};
    lib_test_assert(lib_window_win32_mouse_capture(&c->mouse,(lib_win32_hwnd)1)==0);
    lib_window_win32_test_raw_remove_ok=0;
    lib_test_assert(lib_window_win32_mouse_release(&c->mouse)==LIB_STATUS_IO_ERROR && !c->mouse.captured);
    lib_window_win32_test_raw_remove_ok=1; lib_window_win32_test_raw_binding=(lib_win32_raw_input_device){0};
    /* Failed native activation must give back the reservation, without clipping. */
    for (lib_u32 i = 0u; i < 2u; ++i) {
        lib_u32 before_clips = lib_window_test_host.clips;
        lib_window_win32_test_owner = lib_window_win32_test_focused = LIB_NULL;
        lib_window_win32_test_focus_ok = i != 0u; lib_window_win32_test_capture_ok = 0;
        lib_test_assert(lib_window_win32_mouse_capture(&c->mouse, (lib_win32_hwnd)1) == LIB_STATUS_INVALID_STATE);
        lib_test_assert(!c->mouse.captured && lib_window_win32_test_raw_binding.usUsage == 0u && lib_window_test_host.clips == before_clips);
    }
    lib_window_win32_test_focus_ok = lib_window_win32_test_capture_ok = 1;
    /* Capture succeeded, but activation was lost before the final check. */
    lib_window_win32_test_lose_focus_on_capture = LIB_TRUE;
    for (lib_u32 i = 0u; i < 4u; ++i) {
        lib_u32 before_releases = lib_window_test_host.releases, before_clips = lib_window_test_host.clips;
        lib_window_win32_test_replace_capture = i == 1u;
        lib_window_test_host.release_ok = i != 2u;
        lib_window_win32_test_raw_remove_ok = i != 3u;
        lib_test_assert(lib_window_win32_mouse_capture(&c->mouse, (lib_win32_hwnd)1) ==
            (i < 2u ? LIB_STATUS_INVALID_STATE : LIB_STATUS_IO_ERROR));
        lib_test_assert(!c->mouse.captured && lib_window_test_host.clips == before_clips);
        lib_test_assert(lib_window_test_host.releases == before_releases + (lib_window_win32_test_replace_capture ? 0u : 1u));
        lib_test_assert(lib_window_win32_test_owner == (lib_window_win32_test_replace_capture ? (lib_win32_hwnd)2 : LIB_NULL));
        lib_test_assert(lib_window_win32_test_raw_binding.usUsage == (lib_window_win32_test_raw_remove_ok ? 0u : 2u));
        lib_window_win32_test_raw_binding = (lib_win32_raw_input_device){0};
    }
    lib_window_win32_test_lose_focus_on_capture = lib_window_win32_test_replace_capture = LIB_FALSE;
    lib_window_test_host.release_ok = lib_window_win32_test_raw_remove_ok = 1;
    lib_window_win32_test_clip_query_fails=LIB_TRUE;
    lib_test_assert(lib_window_win32_mouse_capture(&c->mouse,(lib_win32_hwnd)1)==LIB_STATUS_IO_ERROR);
    lib_test_assert(!c->mouse.captured && lib_window_win32_test_owner==LIB_NULL && lib_window_win32_test_raw_binding.usUsage==0u);
    lib_window_win32_test_clip_query_fails=LIB_FALSE;
    lib_window_win32_test_contend_on_callback = LIB_TRUE;
    lib_test_assert(lib_window_win32_mouse_capture(&c->mouse, (lib_win32_hwnd)1) == LIB_STATUS_OK);
    lib_test_assert(lib_window_win32_mouse_release(&c->mouse) == LIB_STATUS_OK);
    lib_window_win32_test_contend_on_callback = LIB_FALSE;
    lib_window_win32_test_check_competing_bindings();
}

static lib_bool lib_window_win32_test_decline(void *context, lib_window_paint *paint)
{
    (void)paint;
    ++*(lib_u32 *)context;
    return LIB_FALSE;
}

static void lib_window_win32_test_background(void)
{
    const lib_window_callbacks callbacks = { .paint = lib_window_win32_test_decline };
    lib_u32 calls = 0;
    lib_window window = { .callbacks = &callbacks, .context = &calls,
        .geometry = { .client_width = 640, .client_height = 480 } };
    const lib_win32_hdc dc = (lib_win32_hdc)2;
    lib_window_test_host.margins = 0;
    lib_test_assert(lib_window_win32_paint(&window, dc));
    lib_test_assert(lib_window_test_host.margins == 1 && calls == 0);
    window.surface.dc = (lib_win32_hdc)1;
    lib_test_assert(lib_window_win32_paint(&window, dc));
    lib_test_assert(lib_window_test_host.margins == 2 && calls == 0);
    window.surface.valid = LIB_TRUE;
    lib_test_assert(lib_window_win32_paint(&window, dc));
    lib_test_assert(lib_window_test_host.margins == 3 && calls == 1);
    lib_window_test_host.fail_margin = LIB_TRUE;
    lib_test_assert(!lib_window_win32_paint(&window, dc));
    lib_window_test_host.fail_margin = LIB_FALSE;
}

void lib_window_test_probe_host(void)
{
    lib_window_win32_test_background();
    lib_window_win32_test_title();
    lib_window_win32_test_cleanup();
    lib_window_win32_test_limits();
    lib_test_assert(lib_window_capture(&lib_window_win32_test_native) == LIB_STATUS_OK);
    lib_window_win32_test_short_record();
    lib_test_assert(lib_window_release(&lib_window_win32_test_native) == LIB_STATUS_OK);
    lib_window_win32_test_registration();
}
