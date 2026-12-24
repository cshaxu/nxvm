/* Copyright 2012-2026 Neko. */
#ifndef NXVM_HARDWARE_CHIPS_KEYBOARD_KEYBOARD_H
#define NXVM_HARDWARE_CHIPS_KEYBOARD_KEYBOARD_H
#include "nxvm-hardware/chips/keyboard/keyboard_interface.h"

typedef enum nxvm_hardware_chips_keyboard_parameter {
    NXVM_HARDWARE_CHIPS_KEYBOARD_PARAMETER_NONE,
    NXVM_HARDWARE_CHIPS_KEYBOARD_PARAMETER_LEDS,
    NXVM_HARDWARE_CHIPS_KEYBOARD_PARAMETER_TYPEMATIC,
    NXVM_HARDWARE_CHIPS_KEYBOARD_PARAMETER_SCAN_SET,
    NXVM_HARDWARE_CHIPS_KEYBOARD_PARAMETER_KEY_TYPEMATIC,
    NXVM_HARDWARE_CHIPS_KEYBOARD_PARAMETER_KEY_MAKE_BREAK,
    NXVM_HARDWARE_CHIPS_KEYBOARD_PARAMETER_KEY_MAKE
} nxvm_hardware_chips_keyboard_parameter;

struct nxvm_hardware_chips_keyboard_device {
    nxvm_hardware_chips_keyboard_parameter pending;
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
