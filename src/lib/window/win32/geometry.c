#include "lib/types/os_scalar_interface.h"
#include "lib/window/win32/geometry.h"
#include "lib/window/win32/context.h"

lib_bool lib_window_bounds(lib_window *context, lib_window_rect *out_client,
    lib_i32 *out_border_width, lib_i32 *out_border_height)
{
    lib_win32_hwnd window = context->window;
    lib_win32_rect outer, client;

    if (window == LIB_NULL ||
        !lib_win32_get_window_rect(window, &outer) || !lib_win32_get_client_rect(window, &client))
        return LIB_FALSE;
    if (out_client) *out_client = lib_window_win32_rect_value(&client);
    *out_border_width = (outer.right - outer.left) - (client.right - client.left);
    *out_border_height = (outer.bottom - outer.top) - (client.bottom - client.top);
    return *out_border_width >= 0 && *out_border_height >= 0;
}

lib_window_snap lib_window_win32_snap_state(lib_win32_hwnd window)
{
    /* The explicit maximize command is handled separately. Native maximization
       here is the shell's top snap; arranged (non-maximized) is a side snap. */
    union {
        lib_win32_farproc address;
        lib_win32_is_window_arranged_proc call;
    } arranged;
    if (lib_win32_is_zoomed(window)) return LIB_WINDOW_SNAP_TOP;
    arranged.address = lib_win32_get_proc_address(
        lib_win32_get_module_handle_a("user32.dll"), "IsWindowArranged");
    return arranged.address != LIB_NULL && arranged.call(window) ?
        LIB_WINDOW_SNAP_SIDE : LIB_WINDOW_SNAP_NONE;
}

lib_window_metrics lib_window_get_metrics(const lib_window *context)
{
    return (lib_window_metrics){ context->geometry.client_width, context->geometry.client_height,
        context->surface.width, context->surface.height, context->geometry.sizing };
}

lib_bool lib_window_get_snap(lib_window *context, lib_window_snap *out_snap)
{
    lib_win32_hwnd window = context->window;
    if (lib_win32_is_iconic(window)) return LIB_FALSE;
    *out_snap = lib_window_win32_snap_state(window);
    return LIB_TRUE;
}

void lib_window_restore(lib_window *context)
{
    lib_win32_hwnd window = context->window;
    if (lib_window_win32_snap_state(window) != LIB_WINDOW_SNAP_NONE)
        lib_win32_show_window(window, LIB_WIN32_SW_RESTORE);
}

lib_bool lib_window_default_client_size(lib_i32 *out_width, lib_i32 *out_height)
{
    lib_win32_rect area, border = {0};
    if (!lib_win32_system_parameters_info_w(LIB_WIN32_SPI_GETWORKAREA, 0, &area, 0) ||
        !lib_win32_adjust_window_rect_ex(&border, LIB_WIN32_WS_OVERLAPPEDWINDOW, LIB_WIN32_FALSE, 0))
        return LIB_FALSE;
    *out_width = area.right - area.left - (border.right - border.left);
    *out_height = area.bottom - area.top - (border.bottom - border.top);
    return *out_width > 0 && *out_height > 0;
}

lib_bool lib_window_work_area(lib_window *context, lib_window_rect *out_work)
{
    lib_win32_hwnd window = context->window;
    lib_win32_monitorinfo info = { .cbSize = sizeof(info) };
    lib_win32_hmonitor monitor = lib_win32_monitor_from_window(window, LIB_WIN32_MONITOR_DEFAULTTONEAREST);
    if (!monitor || !lib_win32_get_monitor_info_a(monitor, &info)) return LIB_FALSE;
    *out_work = lib_window_win32_rect_value(&info.rcWork);
    return LIB_TRUE;
}

lib_status lib_window_place(lib_window *context, lib_i32 width,
    lib_i32 height, const lib_window_rect *origin)
{
    lib_win32_hwnd window = context->window;
    return lib_win32_set_window_pos(window, LIB_NULL, origin ? origin->left : 0,
        origin ? origin->top : 0, width, height, LIB_WIN32_SWP_NOZORDER |
        LIB_WIN32_SWP_NOACTIVATE | (origin ? 0 : LIB_WIN32_SWP_NOMOVE)) ?
        LIB_STATUS_OK : LIB_STATUS_IO_ERROR;
}

lib_bool lib_window_border(lib_window *context, lib_i32 width, lib_i32 height,
    lib_i32 *out_width, lib_i32 *out_height)
{
    lib_win32_hwnd window = context->window;
    lib_win32_rect outer = {0, 0, width, height};
    lib_win32_dword style = (lib_win32_dword)lib_win32_get_window_long_ptr_a(window, LIB_WIN32_GWL_STYLE);
    lib_win32_dword extended = (lib_win32_dword)lib_win32_get_window_long_ptr_a(window, LIB_WIN32_GWL_EXSTYLE);
    if (!lib_win32_adjust_window_rect_ex(&outer, style, LIB_WIN32_FALSE, extended)) return LIB_FALSE;
    *out_width = outer.right - outer.left - width;
    *out_height = outer.bottom - outer.top - height;
    return LIB_TRUE;
}

lib_bool lib_window_win32_constrain_sizing(lib_window *context, lib_win32_wparam edge,
    lib_win32_rect *outer)
{
    static const lib_window_edge edges[] = {
        [LIB_WIN32_WMSZ_LEFT] = LIB_WINDOW_EDGE_LEFT,
        [LIB_WIN32_WMSZ_RIGHT] = LIB_WINDOW_EDGE_RIGHT,
        [LIB_WIN32_WMSZ_TOP] = LIB_WINDOW_EDGE_TOP,
        [LIB_WIN32_WMSZ_BOTTOM] = LIB_WINDOW_EDGE_BOTTOM,
        [LIB_WIN32_WMSZ_TOPLEFT] = LIB_WINDOW_EDGE_TOPLEFT,
        [LIB_WIN32_WMSZ_TOPRIGHT] = LIB_WINDOW_EDGE_TOPRIGHT,
        [LIB_WIN32_WMSZ_BOTTOMLEFT] = LIB_WINDOW_EDGE_BOTTOMLEFT,
        [LIB_WIN32_WMSZ_BOTTOMRIGHT] = LIB_WINDOW_EDGE_BOTTOMRIGHT
    };
    lib_window_rect value;
    /* Snap restoration can send 9 instead of an edge. */
    lib_window_edge side = edge >= LIB_WIN32_WMSZ_LEFT && edge <= LIB_WIN32_WMSZ_BOTTOMRIGHT
        ? edges[edge] : LIB_WINDOW_EDGE_UNKNOWN;
    if (outer) value = lib_window_win32_rect_value(outer);
    lib_status status = context->callbacks->sizing(context->context, side, outer ? &value : LIB_NULL);
    if (status == LIB_STATUS_UNSUPPORTED) return LIB_FALSE;
    if (status != LIB_STATUS_OK) context->callbacks->failure(context->context, status);
    else {
        if (outer) lib_window_win32_rect_store(outer, &value);
        context->geometry.sizing = LIB_TRUE;
    }
    return LIB_TRUE;
}

void lib_window_measure(lib_window *context)
{
    lib_win32_rect client;
    if (!lib_win32_get_client_rect(context->window, &client)) {
        context->callbacks->failure(context->context, LIB_STATUS_IO_ERROR);
        return;
    }
    context->geometry.client_width = client.right - client.left;
    context->geometry.client_height = client.bottom - client.top;
}

static lib_bool lib_window_win32_enter_fullscreen(lib_win32_hwnd window, lib_window *context)
{
    lib_win32_monitorinfo info = { .cbSize = sizeof(info) };
    lib_win32_hmonitor monitor = lib_win32_monitor_from_window(window, LIB_WIN32_MONITOR_DEFAULTTONEAREST);
    context->windowed.length = sizeof(context->windowed);
    if (!lib_win32_get_monitor_info_a(monitor, &info) ||
        !lib_win32_get_window_placement(window, &context->windowed)) return LIB_FALSE;
    /* A placement saved before first show must restore a visible window. */
    if (context->windowed.showCmd == LIB_WIN32_SW_HIDE) context->windowed.showCmd = LIB_WIN32_SW_SHOWNA;
    if (lib_win32_is_zoomed(window)) lib_win32_show_window(window, LIB_WIN32_SW_RESTORE);
    lib_win32_long_ptr style = lib_win32_get_window_long_ptr_a(window, LIB_WIN32_GWL_STYLE);
    if (!lib_win32_set_window_long_ptr_a(window, LIB_WIN32_GWL_STYLE,
            (style & ~LIB_WIN32_WS_OVERLAPPEDWINDOW) | LIB_WIN32_WS_POPUP)) return LIB_FALSE;
    lib_win32_rect bounds = info.rcMonitor;
    return lib_win32_set_window_pos(window, LIB_NULL, bounds.left, bounds.top,
        bounds.right - bounds.left, bounds.bottom - bounds.top,
        LIB_WIN32_SWP_FRAMECHANGED | LIB_WIN32_SWP_NOACTIVATE);
}

static lib_bool lib_window_win32_leave_fullscreen(lib_win32_hwnd window, lib_window *context)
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

lib_bool lib_window_set_fullscreen(lib_window *context, lib_bool enabled)
{
    lib_win32_hwnd window = context->window;
    /* Native placement sends synchronous size messages. Report only settled bounds. */
    lib_bool moving = context->geometry.moving;
    context->geometry.moving = LIB_TRUE;
    lib_bool ok = enabled ? lib_window_win32_enter_fullscreen(window, context) :
        lib_window_win32_leave_fullscreen(window, context);
    context->geometry.moving = moving;
    return ok;
}

void lib_window_win32_initial_bounds(const lib_window_callbacks *callbacks,
    lib_i32 *out_left, lib_i32 *out_top, lib_i32 *out_width,
    lib_i32 *out_height)
{
    lib_win32_point point = { 0, 0 };
    lib_win32_monitorinfo monitor_info;
    lib_win32_hmonitor monitor;
    lib_window_rect work = {0}, fitted;

    (void)lib_win32_get_cursor_pos(&point);
    monitor = lib_win32_monitor_from_point(point, LIB_WIN32_MONITOR_DEFAULTTOPRIMARY);
    lib_win32_zero_memory(&monitor_info, sizeof(monitor_info));
    monitor_info.cbSize = sizeof(monitor_info);
    if (monitor && lib_win32_get_monitor_info_a(monitor, &monitor_info))
        work = lib_window_win32_rect_value(&monitor_info.rcWork);
    lib_bool positioned = callbacks->initial_bounds(&work, &fitted);
    *out_left = positioned ? fitted.left : LIB_WIN32_CW_USEDEFAULT;
    *out_top = positioned ? fitted.top : 0;
    *out_width = fitted.right - fitted.left;
    *out_height = fitted.bottom - fitted.top;
}
