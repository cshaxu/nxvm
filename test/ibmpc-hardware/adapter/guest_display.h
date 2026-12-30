#ifndef IBMPC_HARDWARE_TEST_ADAPTER_GUEST_DISPLAY_FRAME_H
#define IBMPC_HARDWARE_TEST_ADAPTER_GUEST_DISPLAY_FRAME_H
#include "lib/types/scalar_interface.h"
#include "ibmpc-hardware/chips/video/video_values_interface.h"

#define IBMPC_HARDWARE_TEST_ADAPTER_GUEST_DISPLAY_MAX_CELLS (IBMPC_HARDWARE_CHIPS_VIDEO_MAX_COLUMNS * IBMPC_HARDWARE_CHIPS_VIDEO_MAX_ROWS)

typedef enum ibmpc_hardware_test_adapter_guest_display_kind {
    IBMPC_HARDWARE_TEST_ADAPTER_GUEST_DISPLAY_KIND_TEXT,
    IBMPC_HARDWARE_TEST_ADAPTER_GUEST_DISPLAY_KIND_INDEXED_PIXELS
} ibmpc_hardware_test_adapter_guest_display_kind;

typedef struct ibmpc_hardware_test_adapter_guest_display_frame {
    ibmpc_hardware_test_adapter_guest_display_kind kind;
    lib_u8 characters[IBMPC_HARDWARE_TEST_ADAPTER_GUEST_DISPLAY_MAX_CELLS];
    lib_u8 attributes[IBMPC_HARDWARE_TEST_ADAPTER_GUEST_DISPLAY_MAX_CELLS];
    lib_u16 columns;
    lib_u16 rows;
    lib_u8 text_cell_height;
    lib_u8 cursor_top;
    lib_u8 cursor_bottom;
    /* Copied text coordinates are column then row. */
    lib_u8 cursor_x;
    lib_u8 cursor_y;
    lib_i32 cursor_visible;
    lib_i32 buffer_changed;
    lib_i32 cursor_changed;
    lib_u8 text_glyphs_present;
    lib_u8 text_glyphs[IBMPC_HARDWARE_CHIPS_VIDEO_TEXT_GLYPH_BYTES];
    lib_u16 pixel_width;
    lib_u16 pixel_height;
    lib_u8 pixels[IBMPC_HARDWARE_CHIPS_VIDEO_PIXEL_CAPACITY];
    lib_u32 palette_rgb[IBMPC_HARDWARE_CHIPS_VIDEO_PALETTE_ENTRIES];
    lib_u64 generation;
} ibmpc_hardware_test_adapter_guest_display_frame;

#endif
