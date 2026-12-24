#ifndef LIB_WINDOW_WIN32_MOUSE_H
#define LIB_WINDOW_WIN32_MOUSE_H

#include "lib/window/window_interface.h"
#include "lib/types/os_window_interface.h"
#include "lib/types/os_scalar_interface.h"

/* Host-only relative-pointer state. The caller owns input-device buttons and
 * lifecycle policy; this component owns explicit Win32 client capture only. */
typedef struct lib_window_win32_mouse {
    lib_bool captured;
    lib_win32_hwnd window;
    lib_win32_rect bounds;
    lib_win32_handle device;
    lib_win32_word coordinate_flags;
    lib_i32 desktop_width, desktop_height;
} lib_window_win32_mouse;

lib_status lib_window_win32_mouse_release(lib_window_win32_mouse *mouse);
lib_bool lib_window_win32_mouse_refresh_bounds(lib_window_win32_mouse *mouse);
lib_status lib_window_win32_mouse_capture(lib_window_win32_mouse *mouse,
    lib_win32_hwnd window);
lib_bool lib_window_win32_mouse_move(lib_window_win32_mouse *mouse, lib_window *context,
    lib_win32_lparam record);
#endif
