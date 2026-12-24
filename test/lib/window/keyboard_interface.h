#ifndef LIB_WINDOW_TEST_KEYBOARD_INTERFACE_H
#define LIB_WINDOW_TEST_KEYBOARD_INTERFACE_H

#include "lib/window/window_interface.h"

lib_window *lib_window_test_keyboard_attach(const lib_window_callbacks *callbacks, void *logic);
void lib_window_test_keyboard_key(lib_bool down, lib_key key, lib_u16 scan, lib_u16 count);
void lib_window_test_keyboard_text(lib_u16 unit, lib_u16 count);
void lib_window_test_keyboard_packet(void);
void lib_window_test_keyboard_unfocus(lib_bool deactivate);
lib_u32 lib_window_test_keyboard_translations(void);

#endif
