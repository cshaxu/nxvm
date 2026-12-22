#ifndef KVM_WINDOW_WIN32_CONTEXT_H
#define KVM_WINDOW_WIN32_CONTEXT_H

#include "lib/types/atomic_interface.h"
#include "lib/types/os_scalar_interface.h"
#include "lib/types/os_sync_interface.h"
#include "lib/base/input_adapter_interface.h"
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

typedef struct kvm_win32_input_state {
    base_keyboard_decoder keyboard_normalizer;
    lib_bool left_button;
    lib_bool right_button;
    lib_i64 pending_mouse_dx;
    lib_i64 pending_mouse_dy;
    lib_u32 pending_mouse_buttons;
    lib_bool mouse_delivery_posted;
    kvm_win32_mouse mouse;
} kvm_win32_input_state;

typedef struct kvm_win32_geometry {
    lib_u32 client_surface_width;
    lib_u32 client_surface_height;
    lib_i32 client_width;
    lib_i32 client_height;
    lib_u32 scale_pixels;
    lib_u32 scale_source;
    lib_bool correcting_aspect;
    lib_bool sizing;
    lib_bool moving;
    kvm_win32_snap snap;
} kvm_win32_geometry;

/* Only the viewport slot is shared with the consuming thread. */
typedef struct kvm_win32_viewport_slot {
    lib_win32_srwlock lock;
    kvm_window_viewport latest;
    lib_bool pending;
} kvm_win32_viewport_slot;

typedef struct kvm_win32_window_context {
    kvm_window *component;
    const kvm_window_frame *frame;
    kvm_win32_surface surface;
    kvm_win32_input_state input_state;
    kvm_win32_geometry geometry;
    kvm_win32_viewport_slot viewport_slot;
    lib_win32_point sizing_origin;
    lib_win32_get_dpi_for_window_proc get_dpi;
    lib_win32_window_placement windowed;
    lib_bool fullscreen;
    lib_bool frozen;
    lib_bool cursor_blink_visible;
    lib_win32_dword cursor_blink_due;
    lib_win32_hcursor transparent_cursor;
    lib_win32_hwnd window;
    lib_bool consuming;
    lib_bool notified;
    volatile lib_win32_long notification_pending;
} kvm_win32_window_context;

static inline lib_bool win32_window_adaptive(const kvm_win32_window_context *context)
{
    return context->fullscreen || context->component->content_policy == KVM_WINDOW_CONTENT_ADAPTIVE;
}

static inline lib_bool win32_window_accepting_input(const kvm_win32_window_context *context)
{
    return context != LIB_NULL && context->component != LIB_NULL &&
        lib_atomic_i32_load_explicit(&context->component->base.stopping,
            LIB_MEMORY_ORDER_ACQUIRE) == 0;
}

lib_bool win32_window_toggle_fullscreen(lib_win32_hwnd window, kvm_win32_window_context *context);
void win32_window_initial_bounds(lib_i32 *left, lib_i32 *top, lib_i32 *width,
    lib_i32 *height);
void win32_window_capture_client_size(lib_win32_hwnd window,
    kvm_win32_window_context *context);
void win32_window_resize_client(lib_win32_hwnd window,
    kvm_win32_window_context *context, lib_u32 width, lib_u32 height,
    lib_bool automatic);
void win32_window_scale_size(lib_win32_hwnd window,
    kvm_win32_window_context *context);
void win32_window_scale_zoom(lib_win32_hwnd window,
    kvm_win32_window_context *context, lib_bool natural);

#endif
