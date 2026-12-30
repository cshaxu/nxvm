/* Copyright 2012-2026 Neko. */
#ifndef IBMPC_HARDWARE_CHIPS_KEYBOARD_KEYBOARD_H
#define IBMPC_HARDWARE_CHIPS_KEYBOARD_KEYBOARD_H
#include "ibmpc-hardware/chips/keyboard/keyboard_interface.h"

typedef enum ibmpc_hardware_chips_keyboard_parameter {
    IBMPC_HARDWARE_CHIPS_KEYBOARD_PARAMETER_NONE,
    IBMPC_HARDWARE_CHIPS_KEYBOARD_PARAMETER_LEDS,
    IBMPC_HARDWARE_CHIPS_KEYBOARD_PARAMETER_TYPEMATIC,
    IBMPC_HARDWARE_CHIPS_KEYBOARD_PARAMETER_SCAN_SET,
    IBMPC_HARDWARE_CHIPS_KEYBOARD_PARAMETER_KEY_TYPEMATIC,
    IBMPC_HARDWARE_CHIPS_KEYBOARD_PARAMETER_KEY_MAKE_BREAK,
    IBMPC_HARDWARE_CHIPS_KEYBOARD_PARAMETER_KEY_MAKE
} ibmpc_hardware_chips_keyboard_parameter;

struct ibmpc_hardware_chips_keyboard_device {
    ibmpc_hardware_chips_keyboard_parameter pending;
    lib_u8 scan_set;
    lib_u8 leds;
    lib_u8 typematic;
    lib_u8 key_types[0x85];
    lib_u8 repeat_bytes[8];
    lib_u8 repeat_count;
    lib_u8 input_prefix[8];
    lib_u8 input_count;
    lib_u8 last_output;
    lib_u8 previous_output;
    lib_bool scanning;
    lib_bool has_output;
    lib_bool bat_pending;
    lib_bool startup_released;
    lib_u32 nominal_initial_ticks;
    lib_u32 nominal_repeat_ticks;
    lib_u32 initial_ticks;
    lib_u32 repeat_ticks;
    lib_u64 remaining_ticks;
};
#endif
