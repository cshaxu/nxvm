#ifndef KVM_WINDOW_WIN32_CONTEXT_H
#define KVM_WINDOW_WIN32_CONTEXT_H

#include "lib/kvm-window/worker.h"
#include "lib/types/os_scalar_interface.h"
#include "lib/types/os_sync_interface.h"
#include "lib/types/os_window_interface.h"
#include "lib/kvm-window/window.h"
#include "lib/kvm-window/render.h"
#include "lib/kvm-window/win32/geometry.h"
#include "lib/kvm-window/win32/mouse.h"

typedef struct kvm_win32_surface {
    lib_win32_hdc dc;
    lib_win32_hbitmap bitmap;
    lib_win32_hgdiobj previous_bitmap;
    lib_u32 *pixels;
    lib_u32 width;
    lib_u32 height;
    lib_bool valid;
} kvm_win32_surface;

typedef struct kvm_win32_geometry {
    lib_u32 client_surface_width;
    lib_u32 client_surface_height;
    lib_i32 client_width;
    lib_i32 client_height;
    lib_bool correcting_aspect;
    lib_bool sizing;
    lib_bool moving;
    kvm_win32_snap snap;
} kvm_win32_geometry;

typedef struct kvm_win32_window_context {
    kvm_window_state logic;
    kvm_win32_surface surface;
    kvm_win32_mouse mouse;
    kvm_win32_geometry geometry;
    lib_win32_srwlock viewport_lock;
    lib_win32_point sizing_origin;
    lib_win32_get_dpi_for_window_proc get_dpi;
    lib_win32_window_placement windowed;
    lib_win32_hcursor transparent_cursor;
    lib_win32_hwnd window;
    lib_bool consuming;
    lib_bool notified;
    volatile lib_win32_long notification_pending;
} kvm_win32_window_context;

static inline lib_bool win32_window_accepting_input(const kvm_win32_window_context *context)
{
    return context && kvm_window_running(&context->logic);
}

void win32_window_initial_bounds(lib_i32 *left, lib_i32 *top, lib_i32 *width,
    lib_i32 *height);
void win32_window_capture_client_size(lib_win32_hwnd window,
    kvm_win32_window_context *context);
void win32_window_resize_client(lib_win32_hwnd window,
    kvm_win32_window_context *context, lib_bool automatic);
void win32_window_scale_size(lib_win32_hwnd window,
    kvm_win32_window_context *context);
void win32_window_scale_zoom(lib_win32_hwnd window,
    kvm_win32_window_context *context, lib_bool natural);

#endif
