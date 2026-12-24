#ifndef LIB_WINDOW_WIN32_GEOMETRY_H
#define LIB_WINDOW_WIN32_GEOMETRY_H

#include "lib/window/window_interface.h"
#include "lib/types/scalar_interface.h"

#include "lib/types/os_window_interface.h"

/* Native rectangle marshalling only; all arithmetic belongs to geometry.c. */
static inline lib_window_rect lib_window_win32_rect_value(const lib_win32_rect *r)
{
    return (lib_window_rect) { r->left, r->top, r->right, r->bottom };
}
static inline void lib_window_win32_rect_store(lib_win32_rect *to, const lib_window_rect *r)
{
    to->left = r->left;
    to->top = r->top;
    to->right = r->right;
    to->bottom = r->bottom;
}
lib_window_snap lib_window_win32_snap_state(lib_win32_hwnd window);
lib_bool lib_window_win32_constrain_sizing(lib_window *context, lib_win32_wparam edge,
    lib_win32_rect *outer);
#endif
