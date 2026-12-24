#ifndef LIB_WINDOW_WIN32_PRESENTATION_H
#define LIB_WINDOW_WIN32_PRESENTATION_H

#include "lib/window/win32/context.h"

#define LIB_WINDOW_WIN32_CURSOR_TIMER 1u

lib_status lib_window_win32_destroy_surface(lib_window_win32_surface *surface);
void lib_window_win32_present(lib_win32_hwnd window, lib_window *context);

#endif
