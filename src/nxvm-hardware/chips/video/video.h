#ifndef NXVM_HARDWARE_CHIPS_VIDEO_VIDEO_H
#define NXVM_HARDWARE_CHIPS_VIDEO_VIDEO_H
#include "nxvm-hardware/chips/video/video_interface.h"
#define NXVM_HARDWARE_CHIPS_VIDEO_VIDEO_BASE 0x000b8000u
#define NXVM_HARDWARE_CHIPS_VIDEO_VIDEO_BYTES 0x00004000u
#define NXVM_HARDWARE_CHIPS_VIDEO_TEXT_BASE NXVM_HARDWARE_CHIPS_VIDEO_VIDEO_BASE
#define NXVM_HARDWARE_CHIPS_VIDEO_TEXT_BYTES NXVM_HARDWARE_CHIPS_VIDEO_VIDEO_BYTES
#define NXVM_HARDWARE_CHIPS_VIDEO_CGA_TEXT_MAX_ROWS 25u
#define NXVM_HARDWARE_CHIPS_VIDEO_CRTC_EGA_LAST 0x18u
#define NXVM_HARDWARE_CHIPS_VIDEO_CRTC_REGISTER_COUNT \
    (NXVM_HARDWARE_CHIPS_VIDEO_CRTC_EGA_LAST + 1u)
#define NXVM_HARDWARE_CHIPS_VIDEO_EGA_APERTURE_BASE 0x000a0000u
#define NXVM_HARDWARE_CHIPS_VIDEO_EGA_APERTURE_BYTES 0x00010000u
/* Register the full EGA CPU-decode span.  Graphics Controller register 6
 * selects a smaller active window inside this span. */
#define NXVM_HARDWARE_CHIPS_VIDEO_EGA_CPU_DECODE_BYTES 0x00020000u
#define NXVM_HARDWARE_CHIPS_VIDEO_SEQUENCER_REGISTER_COUNT 5u
#define NXVM_HARDWARE_CHIPS_VIDEO_GRAPHICS_REGISTER_COUNT \
    NXVM_HARDWARE_CHIPS_VIDEO_EGA_GRAPHICS_REGISTER_COUNT
#define NXVM_HARDWARE_CHIPS_VIDEO_ATTRIBUTE_REGISTER_COUNT \
    NXVM_HARDWARE_CHIPS_VIDEO_EGA_ATTRIBUTE_REGISTER_COUNT
#define NXVM_HARDWARE_CHIPS_VIDEO_EGA_PLANES 4u
#define NXVM_HARDWARE_CHIPS_VIDEO_EGA_PLANE_BYTES NXVM_HARDWARE_CHIPS_VIDEO_EGA_APERTURE_BYTES


typedef void *(*nxvm_hardware_chips_video_allocate_zero)(void *context,
    lib_size count, lib_size byte_count);

typedef struct nxvm_hardware_chips_video_data {
    nxvm_hardware_chips_video_allocate_zero allocate_zero;
    void *allocate_context;
    lib_u8 crtc_index;
    lib_u8 crtc[NXVM_HARDWARE_CHIPS_VIDEO_CRTC_REGISTER_COUNT];
    lib_u8 mode_control;
    lib_u8 color_select;
    nxvm_hardware_chips_video_ega_personality ega_personality;
    lib_u8 ega_external_configured;
    lib_u8 ega_miscellaneous_output;
    lib_u8 ega_feature_control;
    nxvm_hardware_chips_video_ega_sequencer_config ega_sequencer;
    lib_u8 sequencer_index;
    lib_u8 sequencer[NXVM_HARDWARE_CHIPS_VIDEO_SEQUENCER_REGISTER_COUNT];
    lib_u8 ega_sequencer_configured;
    nxvm_hardware_chips_video_ega_controller_config ega_controller;
    lib_u8 graphics_index;
    lib_u8 graphics[NXVM_HARDWARE_CHIPS_VIDEO_GRAPHICS_REGISTER_COUNT];
    lib_u8 attribute_index;
    lib_u8 attribute[NXVM_HARDWARE_CHIPS_VIDEO_ATTRIBUTE_REGISTER_COUNT];
    lib_u8 attribute_data_phase;
    lib_u8 attribute_display_enabled;
    lib_u8 ega_controller_configured;
    lib_u8 vga_configured;
    lib_u8 vga_dac_mask;
    lib_u8 vga_dac_read_index;
    lib_u8 vga_dac_write_index;
    lib_u8 vga_dac_read_component;
    lib_u8 vga_dac_write_component;
    lib_u8 vga_dac[NXVM_HARDWARE_CHIPS_VIDEO_PALETTE_ENTRIES][3u];
    lib_u8 ega_planar_enabled;
    lib_u8 *ega_planar_vram;
    lib_u8 ega_latches[NXVM_HARDWARE_CHIPS_VIDEO_EGA_PLANES];
    lib_u64 captured_generation;
    nxvm_hardware_chips_video_text_timing text_timing;
    nxvm_hardware_chips_video_text_glyph_config text_glyphs;
    lib_u32 ega_line_dots;
    lib_u32 ega_field_dots;
    lib_u32 ega_blank_start;
    lib_u64 raster_phase;
    lib_u8 field_phase;
    lib_bool vertical_interrupt_pending;
    lib_u8 crtc_initialized;
    lib_u8 cga_logical_raster_started;
    lib_u16 columns;
    lib_u16 rows;
    lib_i32 color_enabled;
    lib_u8 cga_lightpen_latched;
    lib_u64 dirty_generation;
    lib_i32 captured;
    nxvm_hardware_chips_video_kind captured_kind;
    lib_u8 captured_mode_control;
    lib_u8 captured_color_select;
    lib_u8 text_cells[NXVM_HARDWARE_CHIPS_VIDEO_MAX_COLUMNS *
        NXVM_HARDWARE_CHIPS_VIDEO_MAX_ROWS * 2u];
    lib_u8 graphics_bytes[NXVM_HARDWARE_CHIPS_VIDEO_VIDEO_BYTES];
    lib_u8 cga_vram[NXVM_HARDWARE_CHIPS_VIDEO_VIDEO_BYTES];
    lib_u8 cga_memory_configured;
    lib_u8 characters[NXVM_HARDWARE_CHIPS_VIDEO_MAX_COLUMNS *
        NXVM_HARDWARE_CHIPS_VIDEO_MAX_ROWS];
    lib_u8 attributes[NXVM_HARDWARE_CHIPS_VIDEO_MAX_COLUMNS *
        NXVM_HARDWARE_CHIPS_VIDEO_MAX_ROWS];
    lib_u8 captured_cursor_top;
    lib_u8 captured_cursor_bottom;
    lib_u16 captured_cursor_address;
    lib_u8 captured_cursor_x;
    lib_u8 captured_cursor_y;
    lib_u16 captured_columns;
    lib_u16 captured_rows;
    lib_u8 captured_text_cell_height;
    lib_bool captured_cursor_visible;
    lib_bool captured_cursor_enabled;
} nxvm_hardware_chips_video_data;

struct nxvm_hardware_chips_video_cga_memory {
    lib_status (*read)(nxvm_hardware_chips_video_device *, lib_u32, lib_u8 *, lib_size);
    lib_status (*write)(nxvm_hardware_chips_video_device *, lib_u32, const lib_u8 *, lib_size);
    lib_status (*query)(nxvm_hardware_chips_video_device *, lib_u32, lib_size, lib_bool);
};

void nxvm_hardware_chips_video_mark_dirty(nxvm_hardware_chips_video_device *adapter);
lib_bool nxvm_hardware_chips_video_memory_range_contains(lib_u32 base, lib_u32 capacity,
    lib_u32 physical, lib_size bytes);

struct nxvm_hardware_chips_video_device {
    const nxvm_hardware_chips_video_cga_memory *cga;
    nxvm_hardware_chips_video_data data;
    lib_u8 *window;
};


void nxvm_hardware_chips_video_set_allocate_zero(nxvm_hardware_chips_video_device *adapter,
    nxvm_hardware_chips_video_allocate_zero callback, void *context);
void nxvm_hardware_chips_video_finalize(nxvm_hardware_chips_video_device *adapter);
#endif
