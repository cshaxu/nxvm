#ifndef LIB_TEST_WINDOW_DESKTOP_INTERFACE_H
#define LIB_TEST_WINDOW_DESKTOP_INTERFACE_H

#include "lib/window/window_interface.h"

void lib_test_window_console(lib_bool create);
void lib_test_window_locate(void);
void lib_test_window_sample_capture(void);
lib_bool lib_test_window_captured(void);
lib_bool lib_test_window_released(void);
lib_bool lib_test_window_alive(void);
lib_bool lib_test_window_double_clicks(void);
lib_bool lib_test_window_popup(void);
void lib_test_window_middle_click(void);
void lib_test_window_close(void);
void lib_test_window_maximize(void);
void lib_test_window_zoom(void);
void lib_test_window_wake(void);
lib_bool lib_test_window_zoomed(void);
lib_window_rect lib_test_window_rect(lib_bool client);
lib_u32 lib_test_window_screen(lib_bool width);
void lib_test_window_resize(lib_i32 width, lib_i32 height);
void lib_test_window_drag(lib_bool start);
void lib_test_window_edges(void);
void lib_test_window_check_work_area(void);
void lib_test_window_watch(void);
void lib_test_window_observe(void);
void lib_test_window_enter_modal(lib_u32 i);
void lib_test_window_check_title(const char *expected);
void lib_test_window_check_exit(void);
void lib_test_window_unwatch(void);

#endif
