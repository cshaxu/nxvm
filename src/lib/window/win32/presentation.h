#ifndef LIB_WINDOW_WIN32_PRESENTATION_H
#define LIB_WINDOW_WIN32_PRESENTATION_H

#include "lib/window/win32/context.h"

#define WIN32_WINDOW_CURSOR_TIMER 1u

lib_status win32_window_destroy_surface(lib_win32_surface *surface);
void win32_window_present(lib_win32_hwnd window, lib_window *context);

#endif
