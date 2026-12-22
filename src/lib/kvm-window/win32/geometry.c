#include "lib/types/os_scalar_interface.h"
#include "lib/kvm-window/win32/geometry.h"
#include "lib/kvm-window/win32/context.h"

static lib_bool kvm_win32_window_decoration(lib_win32_hwnd window, lib_i32 *width, lib_i32 *height)
{
    lib_win32_rect outer;
    lib_win32_rect client;

    if (window == LIB_NULL ||
        !lib_win32_get_window_rect(window, &outer) || !lib_win32_get_client_rect(window, &client))
        return LIB_FALSE;
    *width = (outer.right - outer.left) - (client.right - client.left);
    *height = (outer.bottom - outer.top) - (client.bottom - client.top);
    return *width >= 0 && *height >= 0;
}

kvm_win32_snap kvm_win32_snap_state(lib_win32_hwnd window)
{
    /* The explicit maximize command is handled separately. Native maximization
       here is the shell's top snap; arranged (non-maximized) is a side snap. */
    union {
        lib_win32_farproc address;
        lib_win32_is_window_arranged_proc call;
    } arranged;
    if (lib_win32_is_zoomed(window)) return KVM_WIN32_SNAP_TOP;
    arranged.address = lib_win32_get_proc_address(
        lib_win32_get_module_handle_a("user32.dll"), "IsWindowArranged");
    return arranged.address != LIB_NULL && arranged.call(window) ?
        KVM_WIN32_SNAP_SIDE : KVM_WIN32_SNAP_NONE;
}

lib_status kvm_win32_enforce_client_aspect(lib_win32_hwnd window, lib_u32 source_width,
    lib_u32 source_height, kvm_win32_size_basis basis)
{
    lib_win32_rect client;
    lib_i32 decoration_width;
    lib_i32 decoration_height;
    lib_i32 target_width;
    lib_i32 target_height;

    if (window == LIB_NULL || !lib_win32_get_client_rect(window, &client)) return LIB_STATUS_IO_ERROR;
    if (client.right <= client.left || client.bottom <= client.top) return LIB_STATUS_OK;
    if (source_width == 0u || source_height == 0u || !kvm_win32_window_decoration(window,
            &decoration_width, &decoration_height)) return LIB_STATUS_IO_ERROR;
    /* Fit a native assigned region, or keep the restored axis without a
       desktop cap. Native coordinate capacity is still a hard bound. */
    if (client.right - client.left > LIB_INT32_MAX - decoration_width ||
        client.bottom - client.top > LIB_INT32_MAX - decoration_height ||
        !kvm_window_fit_aspect_size(
            basis == KVM_WIN32_SIZE_HEIGHT ? LIB_INT32_MAX - decoration_width : client.right - client.left,
            basis == KVM_WIN32_SIZE_WIDTH ? LIB_INT32_MAX - decoration_height : client.bottom - client.top,
            source_width, source_height, &target_width, &target_height) ||
        (basis == KVM_WIN32_SIZE_WIDTH && target_width != client.right - client.left) ||
        (basis == KVM_WIN32_SIZE_HEIGHT && target_height != client.bottom - client.top))
        return LIB_STATUS_IO_ERROR;
    if (target_width == client.right - client.left &&
        target_height == client.bottom - client.top) return LIB_STATUS_OK;
    return lib_win32_set_window_pos(window, LIB_NULL, 0, 0, target_width + decoration_width,
        target_height + decoration_height,
        LIB_WIN32_SWP_NOMOVE | LIB_WIN32_SWP_NOZORDER | LIB_WIN32_SWP_NOACTIVATE) ? LIB_STATUS_OK : LIB_STATUS_IO_ERROR;
}

lib_status kvm_win32_maximize_client(lib_win32_hwnd window, lib_u32 source_width,
    lib_u32 source_height)
{
    lib_win32_monitorinfo monitor_info;
    lib_win32_hmonitor monitor;
    lib_i32 decoration_width;
    lib_i32 decoration_height;
    lib_i32 client_width;
    lib_i32 client_height;
    lib_i32 outer_width;
    lib_i32 outer_height;
    lib_i32 available_width;
    lib_i32 available_height;

    if (window == LIB_NULL || source_width == 0u || source_height == 0u ||
        !kvm_win32_window_decoration(window, &decoration_width,
            &decoration_height)) return LIB_STATUS_IO_ERROR;
    monitor = lib_win32_monitor_from_window(window, LIB_WIN32_MONITOR_DEFAULTTONEAREST);
    lib_win32_zero_memory(&monitor_info, sizeof(monitor_info));
    monitor_info.cbSize = sizeof(monitor_info);
    if (monitor == LIB_NULL || !lib_win32_get_monitor_info_a(monitor, &monitor_info)) return LIB_STATUS_IO_ERROR;
    available_width = (monitor_info.rcWork.right - monitor_info.rcWork.left) -
        decoration_width;
    available_height = (monitor_info.rcWork.bottom - monitor_info.rcWork.top) -
        decoration_height;
    if (!kvm_window_fit_aspect_size(available_width, available_height,
            source_width, source_height, &client_width, &client_height)) return LIB_STATUS_IO_ERROR;
    outer_width = client_width + decoration_width;
    outer_height = client_height + decoration_height;
    return lib_win32_set_window_pos(window, LIB_NULL,
        monitor_info.rcWork.left + ((monitor_info.rcWork.right -
            monitor_info.rcWork.left) - outer_width) / 2,
        monitor_info.rcWork.top + ((monitor_info.rcWork.bottom -
            monitor_info.rcWork.top) - outer_height) / 2,
        outer_width, outer_height, LIB_WIN32_SWP_NOZORDER | LIB_WIN32_SWP_NOACTIVATE) ? LIB_STATUS_OK : LIB_STATUS_IO_ERROR;
}

lib_status kvm_win32_resize_client(lib_win32_hwnd window, lib_u32 width,
    lib_u32 height, lib_bool fit_work_area)
{
    lib_win32_rect outer;
    lib_win32_monitorinfo monitor_info;
    lib_win32_hmonitor monitor;
    lib_win32_dword style;
    lib_win32_dword extended_style;

    if (window == LIB_NULL || width == 0u || height == 0u) return LIB_STATUS_IO_ERROR;
    lib_win32_set_rect(&outer, 0, 0, (lib_i32)width, (lib_i32)height);
    style = (lib_win32_dword)lib_win32_get_window_long_ptr_a(window, LIB_WIN32_GWL_STYLE);
    extended_style = (lib_win32_dword)lib_win32_get_window_long_ptr_a(window, LIB_WIN32_GWL_EXSTYLE);
    if (!lib_win32_adjust_window_rect_ex(&outer, style, LIB_WIN32_FALSE, extended_style)) return LIB_STATUS_IO_ERROR;
    monitor = fit_work_area ? lib_win32_monitor_from_window(window,
        LIB_WIN32_MONITOR_DEFAULTTONEAREST) : LIB_NULL;
    lib_win32_zero_memory(&monitor_info, sizeof(monitor_info));
    monitor_info.cbSize = sizeof(monitor_info);
    if (monitor != LIB_NULL && lib_win32_get_monitor_info_a(monitor, &monitor_info)) {
        lib_i32 decoration_width = (outer.right - outer.left) - (lib_i32)width;
        lib_i32 decoration_height = (outer.bottom - outer.top) - (lib_i32)height;
        lib_i32 fitted_width;
        lib_i32 fitted_height;
        kvm_window_rect work = kvm_win32_rect_value(&monitor_info.rcWork);
        if (kvm_window_fit_client_size(&work, decoration_width,
                decoration_height, (lib_i32)width, (lib_i32)height, &fitted_width,
                &fitted_height))
            lib_win32_set_rect(&outer, 0, 0, fitted_width + decoration_width,
                fitted_height + decoration_height);
    }
    return lib_win32_set_window_pos(window, LIB_NULL, 0, 0, outer.right - outer.left,
        outer.bottom - outer.top, LIB_WIN32_SWP_NOMOVE | LIB_WIN32_SWP_NOZORDER |
        LIB_WIN32_SWP_NOACTIVATE) ? LIB_STATUS_OK : LIB_STATUS_IO_ERROR;
}

lib_status kvm_win32_constrain_sizing(lib_win32_hwnd window, lib_win32_wparam edge,
    lib_win32_rect *outer, lib_u32 source_width, lib_u32 source_height)
{
    lib_i32 frame_width, frame_height;
    kvm_window_edge direction;
    kvm_window_rect value;
    if (source_width == 0u || source_height == 0u) return LIB_STATUS_OK;
    switch (edge) {
    case LIB_WIN32_WMSZ_LEFT: direction = KVM_WINDOW_EDGE_LEFT; break;
    case LIB_WIN32_WMSZ_RIGHT: direction = KVM_WINDOW_EDGE_RIGHT; break;
    case LIB_WIN32_WMSZ_TOP: direction = KVM_WINDOW_EDGE_TOP; break;
    case LIB_WIN32_WMSZ_BOTTOM: direction = KVM_WINDOW_EDGE_BOTTOM; break;
    case LIB_WIN32_WMSZ_TOPLEFT: direction = KVM_WINDOW_EDGE_TOPLEFT; break;
    case LIB_WIN32_WMSZ_TOPRIGHT: direction = KVM_WINDOW_EDGE_TOPRIGHT; break;
    case LIB_WIN32_WMSZ_BOTTOMLEFT: direction = KVM_WINDOW_EDGE_BOTTOMLEFT; break;
    case LIB_WIN32_WMSZ_BOTTOMRIGHT: direction = KVM_WINDOW_EDGE_BOTTOMRIGHT; break;
    /* Native snap restoration can supply a non-edge notification (observed 9). */
    default: return LIB_STATUS_UNSUPPORTED;
    }
    if (!outer || !kvm_win32_window_decoration(window, &frame_width, &frame_height)) return LIB_STATUS_IO_ERROR;
    value = kvm_win32_rect_value(outer);
    kvm_window_constrain_sizing(&value, direction, frame_width, frame_height,
        source_width, source_height);
    kvm_win32_rect_store(outer, &value);
    return LIB_STATUS_OK;
}

void win32_window_capture_client_size(lib_win32_hwnd window,
    kvm_win32_window_context *context)
{
    lib_win32_rect client;

    if (window == LIB_NULL || context == LIB_NULL) return;
    if (!lib_win32_get_client_rect(window, &client)) {
        kvm_component_fail(&context->component->base, LIB_STATUS_IO_ERROR);
        return;
    }
    context->geometry.client_width = client.right - client.left;
    context->geometry.client_height = client.bottom - client.top;
}

static void win32_window_enforce_aspect(lib_win32_hwnd window,
    kvm_win32_window_context *context)
{
    lib_status status;
    if (context == LIB_NULL || context->geometry.correcting_aspect != LIB_FALSE ||
        context->surface.width == 0u || context->surface.height == 0u) return;
    if (lib_win32_is_iconic(window)) return;
    kvm_win32_snap snap = kvm_win32_snap_state(window);
    kvm_win32_size_basis basis = snap != KVM_WIN32_SNAP_NONE ? KVM_WIN32_SIZE_FIT :
        context->geometry.snap == KVM_WIN32_SNAP_SIDE ? KVM_WIN32_SIZE_HEIGHT : KVM_WIN32_SIZE_WIDTH;
    /* Observe native state before our synchronous correction. Nested size
       messages must neither consume restoration nor replace the chosen axis. */
    context->geometry.snap = snap;
    context->geometry.correcting_aspect = LIB_TRUE;
    status = kvm_win32_enforce_client_aspect(window, context->surface.width,
        context->surface.height, basis);
    context->geometry.correcting_aspect = LIB_FALSE;
    if (status != LIB_STATUS_OK) kvm_component_fail(&context->component->base, status);
}

void win32_window_resize_client(lib_win32_hwnd window,
    kvm_win32_window_context *context, lib_u32 width, lib_u32 height,
    lib_bool automatic)
{
    if (window == LIB_NULL || context == LIB_NULL || width == 0u || height == 0u ||
        (context->geometry.client_surface_width == width &&
         context->geometry.client_surface_height == height)) return;
    lib_u64 target_width = width, target_height = height;
    lib_bool initial = context->geometry.scale_source == 0u;
    if (automatic && !initial) {
        lib_u32 pixels = context->geometry.scale_pixels;
        lib_u32 source = context->geometry.scale_source;
        /* A snapped window uses its current region without replacing the
           scale to restore when the window leaves that state. */
        if (context->geometry.snap != KVM_WIN32_SNAP_NONE && context->geometry.client_width > 0 &&
            context->geometry.client_surface_width != 0u) {
            pixels = (lib_u32)context->geometry.client_width;
            source = context->geometry.client_surface_width;
        }
        target_width = ((lib_u64)width * pixels + source / 2u) / source;
        target_height = ((lib_u64)height * pixels + source / 2u) / source;
    }
    if (target_width == 0u) target_width = 1u;
    if (target_height == 0u) target_height = 1u;
    if (target_width > LIB_INT32_MAX || target_height > LIB_INT32_MAX) {
        kvm_component_fail(&context->component->base, LIB_STATUS_UNSUPPORTED);
        return;
    }
    /* Programmatic size changes must not replace the user's scale with a
       rounded intermediate ratio or enforce the previous frame's aspect. */
    context->geometry.correcting_aspect = LIB_TRUE;
    lib_status status = kvm_win32_resize_client(window, (lib_u32)target_width,
        (lib_u32)target_height, automatic && initial);
    context->geometry.correcting_aspect = LIB_FALSE;
    if (status != LIB_STATUS_OK) {
        kvm_component_fail(&context->component->base, status);
        return;
    }
    context->geometry.client_surface_width = width;
    context->geometry.client_surface_height = height;
    if (initial || !automatic) {
        win32_window_capture_client_size(window, context);
        if (context->geometry.client_width > 0 && context->geometry.client_height > 0) {
            context->geometry.scale_pixels = (lib_u32)context->geometry.client_width;
            /* A native minimum is not an initial user-selected enlargement. */
            if (initial && automatic && context->geometry.scale_pixels > width)
                context->geometry.scale_pixels = width;
            context->geometry.scale_source = width;
        }
    }
}

void win32_window_scale_size(lib_win32_hwnd window,
    kvm_win32_window_context *context)
{
    kvm_win32_snap previous_snap = context->geometry.snap;
    win32_window_enforce_aspect(window, context);
    /* Restoring a native snap chooses the restored window's scale. */
    if (!context->geometry.correcting_aspect && previous_snap != KVM_WIN32_SNAP_NONE &&
        context->geometry.snap == KVM_WIN32_SNAP_NONE && context->geometry.client_width > 0 &&
        context->geometry.client_height > 0 && context->surface.width != 0u) {
        context->geometry.scale_pixels = (lib_u32)context->geometry.client_width;
        context->geometry.scale_source = context->surface.width;
    }
}

void win32_window_scale_zoom(lib_win32_hwnd window,
    kvm_win32_window_context *context, lib_bool natural)
{
    context->geometry.snap = KVM_WIN32_SNAP_NONE;
    context->geometry.correcting_aspect = LIB_TRUE;
    if (kvm_win32_snap_state(window) != KVM_WIN32_SNAP_NONE)
        lib_win32_show_window(window, LIB_WIN32_SW_RESTORE);
    if (natural) {
        context->geometry.correcting_aspect = LIB_FALSE;
        context->geometry.client_surface_width = context->geometry.client_surface_height = 0u;
        win32_window_resize_client(window, context, context->surface.width,
            context->surface.height, LIB_FALSE);
        return;
    }
    lib_status status = kvm_win32_maximize_client(window, context->surface.width,
        context->surface.height);
    context->geometry.correcting_aspect = LIB_FALSE;
    win32_window_capture_client_size(window, context);
    if (status == LIB_STATUS_OK && context->geometry.client_width > 0) {
        context->geometry.scale_pixels = (lib_u32)context->geometry.client_width;
        context->geometry.scale_source = context->surface.width;
    }
    if (status != LIB_STATUS_OK) kvm_component_fail(&context->component->base, status);
}

static lib_bool win32_window_enter_fullscreen(lib_win32_hwnd window, kvm_win32_window_context *context)
{
    lib_win32_monitorinfo info = { .cbSize = sizeof(info) };
    lib_win32_hmonitor monitor = lib_win32_monitor_from_window(window, LIB_WIN32_MONITOR_DEFAULTTONEAREST);
    context->windowed.length = sizeof(context->windowed);
    if (!lib_win32_get_monitor_info_a(monitor, &info) ||
        !lib_win32_get_window_placement(window, &context->windowed)) return LIB_FALSE;
    context->fullscreen = LIB_TRUE;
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
    context->fullscreen = LIB_FALSE;
    if (!win32_window_adaptive(context))
        win32_window_resize_client(window, context, context->surface.width, context->surface.height, LIB_TRUE);
    return LIB_TRUE;
}

lib_bool win32_window_toggle_fullscreen(lib_win32_hwnd window, kvm_win32_window_context *context)
{
    /* Native placement sends synchronous size messages. Report only settled bounds. */
    lib_bool moving = context->geometry.moving;
    context->geometry.moving = LIB_TRUE;
    lib_bool ok = context->fullscreen ? win32_window_leave_fullscreen(window, context) :
        win32_window_enter_fullscreen(window, context);
    context->geometry.moving = moving;
    return ok;
}

#define WIN32_WINDOW_DEFAULT_WIDTH 680
#define WIN32_WINDOW_DEFAULT_HEIGHT 560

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
    *width = WIN32_WINDOW_DEFAULT_WIDTH;
    *height = WIN32_WINDOW_DEFAULT_HEIGHT;
    (void)lib_win32_get_cursor_pos(&point);
    monitor = lib_win32_monitor_from_point(point, LIB_WIN32_MONITOR_DEFAULTTOPRIMARY);
    lib_win32_zero_memory(&monitor_info, sizeof(monitor_info));
    monitor_info.cbSize = sizeof(monitor_info);
    if (monitor == LIB_NULL || !lib_win32_get_monitor_info_a(monitor, &monitor_info))
        return;
    work = kvm_win32_rect_value(&monitor_info.rcWork);
    if (!kvm_window_fit_outer_rect(&work,
            WIN32_WINDOW_DEFAULT_WIDTH, WIN32_WINDOW_DEFAULT_HEIGHT, &fitted))
        return;
    *left = fitted.left;
    *top = fitted.top;
    *width = fitted.right - fitted.left;
    *height = fitted.bottom - fitted.top;
}
