#ifndef LIB_WINDOW_TEST_DESKTOP_INTERFACE_H
#define LIB_WINDOW_TEST_DESKTOP_INTERFACE_H

#include "lib/window/window_interface.h"

void lib_window_test_desktop_console(lib_bool create);
void lib_window_test_desktop_locate(void);
void lib_window_test_desktop_sample_capture(void);
lib_bool lib_window_test_desktop_captured(void);
lib_bool lib_window_test_desktop_released(void);
lib_bool lib_window_test_desktop_alive(void);
lib_bool lib_window_test_desktop_double_clicks(void);
lib_bool lib_window_test_desktop_popup(void);
void lib_window_test_desktop_middle_click(void);
void lib_window_test_desktop_close(void);
void lib_window_test_desktop_maximize(void);
void lib_window_test_desktop_zoom(void);
void lib_window_test_desktop_wake(void);
lib_bool lib_window_test_desktop_zoomed(void);
lib_window_rect lib_window_test_desktop_rect(lib_bool client);
lib_u32 lib_window_test_desktop_screen(lib_bool width);
void lib_window_test_desktop_resize(lib_i32 width, lib_i32 height);
void lib_window_test_desktop_drag(lib_bool start);
void lib_window_test_desktop_edges(void);
void lib_window_test_desktop_check_work_area(void);
void lib_window_test_desktop_watch(void);
void lib_window_test_desktop_observe(void);
void lib_window_test_desktop_enter_modal(lib_u32 i);
void lib_window_test_desktop_check_title(const char *expected);
void lib_window_test_desktop_check_exit(void);
void lib_window_test_desktop_unwatch(void);

#endif
