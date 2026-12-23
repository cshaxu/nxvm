#ifndef LIB_INPUT_INTERFACE_H
#define LIB_INPUT_INTERFACE_H

#include "lib/types/scalar_interface.h"

typedef lib_u32 lib_key;

enum {
    /* Neutral key identities. Printable keys use their ASCII scalar. These
     * values describe input only; product hotkey interpretation remains an
     * application concern. */
    LIB_KEY_F1 = 0x00010001u,
    LIB_KEY_F2 = 0x00010002u,
    LIB_KEY_F3 = 0x00010003u,
    LIB_KEY_F4 = 0x00010004u,
    LIB_KEY_F5 = 0x00010005u,
    LIB_KEY_F6 = 0x00010006u,
    LIB_KEY_F7 = 0x00010007u,
    LIB_KEY_F8 = 0x00010008u,
    LIB_KEY_F9 = 0x00010009u,
    LIB_KEY_F10 = 0x0001000au,
    LIB_KEY_F11 = 0x0001000bu,
    LIB_KEY_F12 = 0x0001000cu,
    LIB_KEY_ENTER = 0x00020001u,
    LIB_KEY_BACKSPACE = 0x00020002u,
    LIB_KEY_UP = 0x00020003u,
    LIB_KEY_DOWN = 0x00020004u,
    LIB_KEY_LEFT = 0x00020005u,
    LIB_KEY_RIGHT = 0x00020006u,
    LIB_KEY_HOME = 0x00020007u,
    LIB_KEY_END = 0x00020008u,
    LIB_KEY_PAGE_UP = 0x00020009u,
    LIB_KEY_PAGE_DOWN = 0x0002000au,
    LIB_KEY_INSERT = 0x0002000bu,
    LIB_KEY_DELETE = 0x0002000cu,
    LIB_KEY_ESCAPE = 0x00030001u,
    LIB_KEY_TAB = 0x00030002u,
    LIB_KEY_SHIFT = 0x00030003u,
    LIB_KEY_CONTROL = 0x00030004u,
    LIB_KEY_ALT = 0x00030005u,
    LIB_KEY_CAPS_LOCK = 0x00030006u,
    LIB_KEY_NUM_LOCK = 0x00030007u,
    LIB_KEY_SCROLL_LOCK = 0x00030008u,
    LIB_KEY_PAUSE = 0x00030009u,
    LIB_KEY_PRINT_SCREEN = 0x0003000au,
    LIB_KEY_LEFT_WINDOWS = 0x0003000bu,
    LIB_KEY_RIGHT_WINDOWS = 0x0003000cu,
    LIB_KEY_MENU = 0x0003000du,
    LIB_KEY_BREAK = 0x0003000eu,
    LIB_KEY_KEYPAD_0 = 0x00040000u,
    LIB_KEY_KEYPAD_1,
    LIB_KEY_KEYPAD_2,
    LIB_KEY_KEYPAD_3,
    LIB_KEY_KEYPAD_4,
    LIB_KEY_KEYPAD_5,
    LIB_KEY_KEYPAD_6,
    LIB_KEY_KEYPAD_7,
    LIB_KEY_KEYPAD_8,
    LIB_KEY_KEYPAD_9,
    LIB_KEY_KEYPAD_MULTIPLY,
    LIB_KEY_KEYPAD_ADD,
    LIB_KEY_KEYPAD_SUBTRACT,
    LIB_KEY_KEYPAD_DECIMAL,
    LIB_KEY_KEYPAD_DIVIDE,
    LIB_KEY_F13 = 0x0005000du,
    LIB_KEY_F14,
    LIB_KEY_F15,
    LIB_KEY_F16,
    LIB_KEY_F17,
    LIB_KEY_F18,
    LIB_KEY_F19,
    LIB_KEY_F20,
    LIB_KEY_F21,
    LIB_KEY_F22,
    LIB_KEY_F23,
    LIB_KEY_F24,
    LIB_MOUSE_BUTTON_LEFT = 0x01u,
    LIB_MOUSE_BUTTON_RIGHT = 0x02u,
    LIB_MOUSE_BUTTON_MIDDLE = 0x04u,
    LIB_MOUSE_BUTTON_X1 = 0x08u,
    LIB_MOUSE_BUTTON_X2 = 0x10u
};

enum {
    LIB_KEY_FLAG_EXTENDED = 0x01u,
    LIB_KEY_MODIFIER_CONTROL = 0x01u,
    LIB_KEY_MODIFIER_ALT = 0x02u,
    LIB_KEY_MODIFIER_SHIFT = 0x04u
};

/* One Console key edge. Preserve the original virtual key, scan, UTF-16
 * unit and repeat count, including zero. Control bits follow Console input
 * positions; retain all other bits unchanged for record consumers. */
enum {
    LIB_KEY_STATE_RIGHT_ALT = 0x01u,
    LIB_KEY_STATE_LEFT_ALT = 0x02u,
    LIB_KEY_STATE_RIGHT_CONTROL = 0x04u,
    LIB_KEY_STATE_LEFT_CONTROL = 0x08u,
    LIB_KEY_STATE_SHIFT = 0x10u,
    LIB_KEY_STATE_NUM_LOCK = 0x20u,
    LIB_KEY_STATE_SCROLL_LOCK = 0x40u,
    LIB_KEY_STATE_CAPS_LOCK = 0x80u,
    LIB_KEY_STATE_EXTENDED = 0x100u
};

typedef struct lib_key_record {
    lib_u32 control_state;
    lib_u16 virtual_key;
    lib_u16 scan_code;
    lib_u16 utf16;
    lib_u16 repeat_count;
    lib_bool pressed;
} lib_key_record;

/* Copied neutral input. Physical identity is the PC set-1 make code without
 * its break bit; EXTENDED denotes the E0 prefix. Zero means unavailable.
 * Pause uses make code 0x45 without E0 and LIB_KEY_PAUSE (no E1 byte stream);
 * Break retains LIB_KEY_BREAK separately from Pause.
 * Print Screen uses 0x37 with E0. Modifiers retain left/right physical codes.
 * modifiers uses LIB_KEY_MODIFIER_* bits. */
typedef struct lib_key_event {
    lib_key key;
    lib_u16 scan_code;
    lib_u8 flags;
    lib_u8 modifiers;
    lib_bool pressed;
    /* One event per record. Consumers interpret zero repeats as one.
     * A zero key has no physical identity. A nonzero scalar completes
     * a character, never an additional event for a physical key. */
    lib_u16 repeat_count;
    lib_u16 virtual_key;
    lib_u16 source_scan_code;
    lib_u16 utf16;
    lib_u32 control_state;
    lib_u32 scalar;
} lib_key_event;

#endif
