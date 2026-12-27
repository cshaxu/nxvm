#ifndef LIB_WINDOW_WIN32_CONTEXT_H
#define LIB_WINDOW_WIN32_CONTEXT_H

#include "lib/window/window_interface.h"
#include "lib/types/os_scalar_interface.h"
#include "lib/types/os_sync_interface.h"
#include "lib/types/os_window_interface.h"
#include "lib/window/win32/geometry.h"
#include "lib/window/win32/mouse.h"

typedef struct lib_window_win32_surface {
    lib_win32_hdc dc;
    lib_win32_hbitmap bitmap;
    lib_win32_hgdiobj previous_bitmap;
    lib_win32_hgdiobj font;
    lib_u32 *pixels;
    lib_u32 width;
    lib_u32 height;
    lib_bool valid;
} lib_window_win32_surface;

typedef struct lib_window_win32_geometry {
    lib_i32 client_width;
    lib_i32 client_height;
    lib_bool sizing;
    lib_bool moving;
} lib_window_win32_geometry;

struct lib_window {
    const lib_window_callbacks *callbacks;
    void *context;
    lib_window_win32_surface surface;
    lib_window_win32_surface masks;
    lib_window_win32_mouse mouse;
    lib_window_win32_geometry geometry;
    lib_win32_point sizing_origin;
    lib_win32_get_dpi_for_window_proc get_dpi;
    lib_win32_window_placement windowed;
    lib_win32_hcursor transparent_cursor;
    lib_win32_hwnd window;
    lib_win32_dword owner_thread;
    lib_win32_srwlock notification_lock;
    lib_bool consuming;
    lib_bool notified;
    volatile lib_win32_long notification_pending;
};

void lib_window_win32_initial_bounds(const lib_window_callbacks *callbacks,
    lib_i32 *out_left, lib_i32 *out_top, lib_i32 *out_width,
    lib_i32 *out_height);

#endif
