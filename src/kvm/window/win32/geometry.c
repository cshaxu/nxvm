#include "lib/types/os_scalar_interface.h"
#include "kvm/window/win32/geometry.h"
#include "kvm/window/win32/context.h"

lib_bool kvm_window_platform_bounds(kvm_window_state *state, kvm_window_rect *bounds,
    lib_i32 *width, lib_i32 *height)
{
    lib_win32_hwnd window = ((kvm_win32_window_context *)state)->window;
    lib_win32_rect outer, client;

    if (window == LIB_NULL ||
        !lib_win32_get_window_rect(window, &outer) || !lib_win32_get_client_rect(window, &client))
        return LIB_FALSE;
    if (bounds) *bounds = kvm_win32_rect_value(&client);
    *width = (outer.right - outer.left) - (client.right - client.left);
    *height = (outer.bottom - outer.top) - (client.bottom - client.top);
    return *width >= 0 && *height >= 0;
}

kvm_window_snap kvm_win32_snap_state(lib_win32_hwnd window)
{
    /* The explicit maximize command is handled separately. Native maximization
       here is the shell's top snap; arranged (non-maximized) is a side snap. */
    union {
        lib_win32_farproc address;
        lib_win32_is_window_arranged_proc call;
    } arranged;
    if (lib_win32_is_zoomed(window)) return KVM_WINDOW_SNAP_TOP;
    arranged.address = lib_win32_get_proc_address(
        lib_win32_get_module_handle_a("user32.dll"), "IsWindowArranged");
    return arranged.address != LIB_NULL && arranged.call(window) ?
        KVM_WINDOW_SNAP_SIDE : KVM_WINDOW_SNAP_NONE;
}

kvm_window_metrics kvm_window_platform_metrics(const kvm_window_state *state)
{
    const kvm_win32_window_context *context = (const kvm_win32_window_context *)state;
    return (kvm_window_metrics){ context->geometry.client_width, context->geometry.client_height,
        context->surface.width, context->surface.height, context->geometry.sizing };
}

lib_bool kvm_window_platform_snap(kvm_window_state *state, kvm_window_snap *snap)
{
    lib_win32_hwnd window = ((kvm_win32_window_context *)state)->window;
    if (lib_win32_is_iconic(window)) return LIB_FALSE;
    *snap = kvm_win32_snap_state(window);
    return LIB_TRUE;
}

void kvm_window_platform_restore(kvm_window_state *state)
{
    lib_win32_hwnd window = ((kvm_win32_window_context *)state)->window;
    if (kvm_win32_snap_state(window) != KVM_WINDOW_SNAP_NONE)
        lib_win32_show_window(window, LIB_WIN32_SW_RESTORE);
}

lib_bool kvm_window_platform_work_area(kvm_window_state *state, kvm_window_rect *work)
{
    lib_win32_hwnd window = ((kvm_win32_window_context *)state)->window;
    lib_win32_monitorinfo info = { .cbSize = sizeof(info) };
    lib_win32_hmonitor monitor = lib_win32_monitor_from_window(window, LIB_WIN32_MONITOR_DEFAULTTONEAREST);
    if (!monitor || !lib_win32_get_monitor_info_a(monitor, &info)) return LIB_FALSE;
    *work = kvm_win32_rect_value(&info.rcWork);
    return LIB_TRUE;
}

lib_status kvm_window_platform_place(kvm_window_state *state, lib_i32 width,
    lib_i32 height, const kvm_window_rect *origin)
{
    lib_win32_hwnd window = ((kvm_win32_window_context *)state)->window;
    return lib_win32_set_window_pos(window, LIB_NULL, origin ? origin->left : 0,
        origin ? origin->top : 0, width, height, LIB_WIN32_SWP_NOZORDER |
        LIB_WIN32_SWP_NOACTIVATE | (origin ? 0 : LIB_WIN32_SWP_NOMOVE)) ?
        LIB_STATUS_OK : LIB_STATUS_IO_ERROR;
}

lib_bool kvm_window_platform_border(kvm_window_state *state, lib_i32 width, lib_i32 height,
    lib_i32 *dw, lib_i32 *dh)
{
    lib_win32_hwnd window = ((kvm_win32_window_context *)state)->window;
    lib_win32_rect outer = {0, 0, width, height};
    lib_win32_dword style = (lib_win32_dword)lib_win32_get_window_long_ptr_a(window, LIB_WIN32_GWL_STYLE);
    lib_win32_dword extended = (lib_win32_dword)lib_win32_get_window_long_ptr_a(window, LIB_WIN32_GWL_EXSTYLE);
    if (!lib_win32_adjust_window_rect_ex(&outer, style, LIB_WIN32_FALSE, extended)) return LIB_FALSE;
    *dw = outer.right - outer.left - width;
    *dh = outer.bottom - outer.top - height;
    return LIB_TRUE;
}

lib_status kvm_win32_constrain_sizing(kvm_window_state *state, lib_win32_wparam edge,
    lib_win32_rect *outer, lib_u32 source_width, lib_u32 source_height)
{
    lib_i32 frame_width, frame_height;
    static const kvm_window_edge edges[] = {
        [LIB_WIN32_WMSZ_LEFT] = KVM_WINDOW_EDGE_LEFT,
        [LIB_WIN32_WMSZ_RIGHT] = KVM_WINDOW_EDGE_RIGHT,
        [LIB_WIN32_WMSZ_TOP] = KVM_WINDOW_EDGE_TOP,
        [LIB_WIN32_WMSZ_BOTTOM] = KVM_WINDOW_EDGE_BOTTOM,
        [LIB_WIN32_WMSZ_TOPLEFT] = KVM_WINDOW_EDGE_TOPLEFT,
        [LIB_WIN32_WMSZ_TOPRIGHT] = KVM_WINDOW_EDGE_TOPRIGHT,
        [LIB_WIN32_WMSZ_BOTTOMLEFT] = KVM_WINDOW_EDGE_BOTTOMLEFT,
        [LIB_WIN32_WMSZ_BOTTOMRIGHT] = KVM_WINDOW_EDGE_BOTTOMRIGHT
    };
    kvm_window_rect value;
    if (!source_width || !source_height) return LIB_STATUS_OK;
    /* Snap restoration can send 9 instead of an edge. */
    if (edge < LIB_WIN32_WMSZ_LEFT || edge > LIB_WIN32_WMSZ_BOTTOMRIGHT) return LIB_STATUS_UNSUPPORTED;
    if (!outer || !kvm_window_platform_bounds(state, LIB_NULL, &frame_width, &frame_height)) return LIB_STATUS_IO_ERROR;
    value = kvm_win32_rect_value(outer);
    kvm_window_constrain_sizing(&value, edges[edge], frame_width, frame_height,
        source_width, source_height);
    kvm_win32_rect_store(outer, &value);
    return LIB_STATUS_OK;
}

void kvm_window_platform_measure(kvm_window_state *state)
{
    kvm_win32_window_context *context = (kvm_win32_window_context *)state;
    lib_win32_rect client;
    if (!lib_win32_get_client_rect(context->window, &client)) {
        kvm_component_fail(&context->logic.component->base, LIB_STATUS_IO_ERROR);
        return;
    }
    context->geometry.client_width = client.right - client.left;
    context->geometry.client_height = client.bottom - client.top;
}

static lib_bool win32_window_enter_fullscreen(lib_win32_hwnd window, kvm_win32_window_context *context)
{
    lib_win32_monitorinfo info = { .cbSize = sizeof(info) };
    lib_win32_hmonitor monitor = lib_win32_monitor_from_window(window, LIB_WIN32_MONITOR_DEFAULTTONEAREST);
    context->windowed.length = sizeof(context->windowed);
    if (!lib_win32_get_monitor_info_a(monitor, &info) ||
        !lib_win32_get_window_placement(window, &context->windowed)) return LIB_FALSE;
    if (lib_win32_is_zoomed(window)) lib_win32_show_window(window, LIB_WIN32_SW_RESTORE);
    lib_win32_long_ptr style = lib_win32_get_window_long_ptr_a(window, LIB_WIN32_GWL_STYLE);
    if (!lib_win32_set_window_long_ptr_a(window, LIB_WIN32_GWL_STYLE,
            (style & ~LIB_WIN32_WS_OVERLAPPEDWINDOW) | LIB_WIN32_WS_POPUP)) return LIB_FALSE;
    lib_win32_rect bounds = info.rcMonitor;
    return lib_win32_set_window_pos(window, LIB_NULL, bounds.left, bounds.top,
        bounds.right - bounds.left, bounds.bottom - bounds.top, LIB_WIN32_SWP_FRAMECHANGED);
}

static lib_bool win32_window_leave_fullscreen(lib_win32_hwnd window, kvm_win32_window_context *context)
{
    lib_win32_long_ptr style = lib_win32_get_window_long_ptr_a(window, LIB_WIN32_GWL_STYLE);
    if (!lib_win32_set_window_long_ptr_a(window, LIB_WIN32_GWL_STYLE,
            (style & ~LIB_WIN32_WS_POPUP) | LIB_WIN32_WS_OVERLAPPEDWINDOW) ||
        !lib_win32_set_window_placement(window, &context->windowed) ||
        !lib_win32_set_window_pos(window, LIB_NULL, 0, 0, 0, 0, LIB_WIN32_SWP_FRAMECHANGED |
            LIB_WIN32_SWP_NOACTIVATE | LIB_WIN32_SWP_NOMOVE | LIB_WIN32_SWP_NOSIZE |
            LIB_WIN32_SWP_NOZORDER)) return LIB_FALSE;
    return LIB_TRUE;
}

lib_bool kvm_window_platform_set_fullscreen(kvm_window_state *state, lib_bool fullscreen)
{
    kvm_win32_window_context *context = (kvm_win32_window_context *)state;
    lib_win32_hwnd window = context->window;
    /* Native placement sends synchronous size messages. Report only settled bounds. */
    lib_bool moving = context->geometry.moving;
    context->geometry.moving = LIB_TRUE;
    lib_bool ok = fullscreen ? win32_window_enter_fullscreen(window, context) :
        win32_window_leave_fullscreen(window, context);
    context->geometry.moving = moving;
    return ok;
}

void win32_window_initial_bounds(lib_i32 *left, lib_i32 *top, lib_i32 *width,
    lib_i32 *height)
{
    lib_win32_point point = { 0, 0 };
    lib_win32_monitorinfo monitor_info;
    lib_win32_hmonitor monitor;
    kvm_window_rect work, fitted;

    if (left == LIB_NULL || top == LIB_NULL || width == LIB_NULL || height == LIB_NULL) return;
    *left = LIB_WIN32_CW_USEDEFAULT;
    *top = 0;
    *width = KVM_WINDOW_DEFAULT_WIDTH;
    *height = KVM_WINDOW_DEFAULT_HEIGHT;
    (void)lib_win32_get_cursor_pos(&point);
    monitor = lib_win32_monitor_from_point(point, LIB_WIN32_MONITOR_DEFAULTTOPRIMARY);
    lib_win32_zero_memory(&monitor_info, sizeof(monitor_info));
    monitor_info.cbSize = sizeof(monitor_info);
    if (monitor == LIB_NULL || !lib_win32_get_monitor_info_a(monitor, &monitor_info))
        return;
    work = kvm_win32_rect_value(&monitor_info.rcWork);
    if (!kvm_window_fit_outer_rect(&work,
            KVM_WINDOW_DEFAULT_WIDTH, KVM_WINDOW_DEFAULT_HEIGHT, &fitted))
        return;
    *left = fitted.left;
    *top = fitted.top;
    *width = fitted.right - fitted.left;
    *height = fitted.bottom - fitted.top;
}
