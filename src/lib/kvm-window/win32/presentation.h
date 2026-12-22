#ifndef KVM_WINDOW_WIN32_PRESENTATION_H
#define KVM_WINDOW_WIN32_PRESENTATION_H

#include "lib/types/win32/scalar_interface.h"
#include "lib/types/win32/sync_interface.h"
#include "lib/base/input_adapter_interface.h"
#include "lib/types/win32/window_interface.h"
#include "lib/kvm-window/window.h"
#include "lib/kvm-window/render.h"
#include "lib/kvm-window/win32/geometry.h"
#include "lib/kvm-window/win32/mouse.h"

typedef struct kvm_win32_window_context {
    kvm_window *component;
    const kvm_window_frame *frame;
    lib_win32_hdc surface_dc;
    lib_win32_hbitmap surface_bitmap;
    lib_win32_hgdiobj surface_previous_bitmap;
    lib_u32 *surface_pixels;
    lib_u32 surface_width;
    lib_u32 surface_height;
    lib_bool surface_valid;
    base_keyboard_decoder keyboard_normalizer;
    lib_bool left_button;
    lib_bool right_button;
    lib_i64 pending_mouse_dx;
    lib_i64 pending_mouse_dy;
    lib_u32 pending_mouse_buttons;
    lib_bool mouse_delivery_posted;
    kvm_win32_mouse mouse;
    lib_u32 client_surface_width;
    lib_u32 client_surface_height;
    lib_i32 client_width;
    lib_i32 client_height;
    lib_u32 scale_pixels;
    lib_u32 scale_source;
    lib_bool correcting_aspect;
    lib_bool sizing;
    lib_bool moving;
    kvm_window_content_policy policy;
    lib_win32_get_dpi_for_window_proc get_dpi;
    lib_win32_srwlock viewport_lock;
    kvm_window_viewport viewport;
    lib_bool viewport_pending;
    kvm_win32_snap snap;
    lib_bool frozen;
    lib_bool cursor_blink_visible;
    lib_win32_dword cursor_blink_due;
    lib_win32_hcursor transparent_cursor;
    lib_win32_hwnd window;
    lib_bool consuming;
    lib_bool notified;
    volatile lib_win32_long notification_pending;
} kvm_win32_window_context;

lib_status win32_window_destroy_surface(kvm_win32_window_context *context);
lib_bool win32_window_ensure_surface(lib_win32_hwnd window,
    kvm_win32_window_context *context, lib_u32 width, lib_u32 height);
lib_bool win32_window_display_rect(const kvm_win32_window_context *context,
    lib_u32 source_width, lib_u32 source_height, kvm_window_rect *display);
lib_bool win32_window_cursor_rect(lib_win32_hwnd window,
    const kvm_win32_window_context *context, lib_win32_rect *cursor);
lib_bool win32_window_cursor_visible(const kvm_win32_window_context *context);
lib_bool win32_window_paint(kvm_win32_window_context *context,
    lib_win32_hdc dc);
void win32_window_capture_client_size(lib_win32_hwnd window,
    kvm_win32_window_context *context);
void win32_window_resize_client(lib_win32_hwnd window,
    kvm_win32_window_context *context, lib_u32 width, lib_u32 height,
    lib_bool automatic);
void win32_window_fixed_size(lib_win32_hwnd window,
    kvm_win32_window_context *context);
void win32_window_fixed_zoom(lib_win32_hwnd window,
    kvm_win32_window_context *context, lib_bool natural);

#endif
