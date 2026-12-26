#ifndef LIB_WINDOW_TEST_RETIREMENT_INTERFACE_H
#define LIB_WINDOW_TEST_RETIREMENT_INTERFACE_H

#include "lib/window/window_interface.h"

void lib_window_test_retirement_close(void);
lib_window *lib_window_test_retirement_raster(lib_bool fail);
void lib_window_test_retirement_dispose_raster(lib_window *window);
void lib_window_test_retirement_setup(lib_i32 fault, void (*input)(void *));
lib_u32 lib_window_test_retirement_ready(void);
lib_bool lib_window_test_retirement_initial_popup(void);
void lib_window_test_retirement_proceed(void);
void lib_window_test_retirement_wait(lib_window *window);
void lib_window_test_retirement_dispose(void);

#endif
