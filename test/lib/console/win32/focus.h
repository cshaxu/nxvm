#ifndef LIB_CONSOLE_WIN32_TEST_FOCUS_H
#define LIB_CONSOLE_WIN32_TEST_FOCUS_H

#include "lib/types/test_interface.h"
#include "lib/types/os_console_interface.h"
#include "lib/types/os_window_interface.h"

/* Record the exact host sequence without activating a desktop window. */
static lib_win32_hwnd lib_console_win32_test_focus_window;
static lib_win32_bool lib_console_win32_test_minimized, lib_console_win32_test_accepted;
static const char *lib_console_win32_test_focus_steps = "";

static void lib_console_win32_test_focus_step(lib_win32_hwnd window, char step)
{
    lib_test_assert(window == lib_console_win32_test_focus_window && *lib_console_win32_test_focus_steps == step);
    ++lib_console_win32_test_focus_steps;
}

#undef lib_win32_get_console_window
#define lib_win32_get_console_window() (lib_console_win32_test_focus_step(lib_console_win32_test_focus_window, 'W'), lib_console_win32_test_focus_window)
#undef lib_win32_is_iconic
#define lib_win32_is_iconic(w) (lib_console_win32_test_focus_step(w, 'I'), lib_console_win32_test_minimized)
#undef lib_win32_show_window
#define lib_win32_show_window(w, cmd) (lib_console_win32_test_focus_step(w, (cmd) == LIB_WIN32_SW_RESTORE ? 'R' : '?'), lib_console_win32_test_accepted)
#undef lib_win32_set_foreground_window
#define lib_win32_set_foreground_window(w) (lib_console_win32_test_focus_step(w, 'F'), lib_console_win32_test_accepted)
#undef lib_win32_set_active_window
#define lib_win32_set_active_window(w) (lib_console_win32_test_focus_step(w, 'A'), lib_console_win32_test_accepted ? (w) : LIB_NULL)
#undef lib_win32_set_focus
#define lib_win32_set_focus(w) (lib_console_win32_test_focus_step(w, 'K'), lib_console_win32_test_accepted ? (w) : LIB_NULL)

#endif
