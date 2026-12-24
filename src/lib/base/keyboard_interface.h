#ifndef LIB_BASE_KEYBOARD_INTERFACE_H
#define LIB_BASE_KEYBOARD_INTERFACE_H

#include "lib/types/input_interface.h"

/* Resolve one character against the host keyboard layout when possible. */
lib_bool lib_base_keyboard_map_scalar(lib_u32 scalar, lib_key_event *out_input);

#endif
