/* Copyright 2012-2026 Neko. */
#ifndef IBMPC_HARDWARE_CHIPS_VIDEO_VIDEO_VALUES_INTERFACE_H
#define IBMPC_HARDWARE_CHIPS_VIDEO_VIDEO_VALUES_INTERFACE_H
#include "lib/types/scalar_interface.h"

/* Synchronous borrowed backing-memory access. The reader and destination are
 * valid only for the capture call; failure leaves the capture unsuccessful. */
typedef lib_status (*ibmpc_hardware_chips_video_read_bytes)(void *context, lib_u32 address,
    lib_u8 *destination, lib_size byte_count);

typedef struct ibmpc_hardware_chips_video_memory_reader {
    ibmpc_hardware_chips_video_read_bytes read;
    void *context;
} ibmpc_hardware_chips_video_memory_reader;

#define IBMPC_HARDWARE_CHIPS_VIDEO_MAX_COLUMNS 80u
#define IBMPC_HARDWARE_CHIPS_VIDEO_MAX_ROWS 50u
#define IBMPC_HARDWARE_CHIPS_VIDEO_GRAPHICS_WIDTH 320u
#define IBMPC_HARDWARE_CHIPS_VIDEO_CGA_HIGH_RES_WIDTH 640u
#define IBMPC_HARDWARE_CHIPS_VIDEO_GRAPHICS_HEIGHT 200u
#define IBMPC_HARDWARE_CHIPS_VIDEO_EGA_HIGH_RES_HEIGHT 350u
#define IBMPC_HARDWARE_CHIPS_VIDEO_PIXEL_WIDTH 720u
#define IBMPC_HARDWARE_CHIPS_VIDEO_PIXEL_HEIGHT 512u
#define IBMPC_HARDWARE_CHIPS_VIDEO_PIXEL_CAPACITY (IBMPC_HARDWARE_CHIPS_VIDEO_PIXEL_WIDTH * IBMPC_HARDWARE_CHIPS_VIDEO_PIXEL_HEIGHT)
#define IBMPC_HARDWARE_CHIPS_VIDEO_PALETTE_ENTRIES 256u
#define IBMPC_HARDWARE_CHIPS_VIDEO_EGA_GRAPHICS_REGISTER_COUNT 9u
#define IBMPC_HARDWARE_CHIPS_VIDEO_EGA_ATTRIBUTE_REGISTER_COUNT 21u
#define IBMPC_HARDWARE_CHIPS_VIDEO_TEXT_GLYPH_COUNT 256u
#define IBMPC_HARDWARE_CHIPS_VIDEO_TEXT_GLYPH_DEFAULT_ROWS 16u
#define IBMPC_HARDWARE_CHIPS_VIDEO_TEXT_GLYPH_ROWS 32u
#define IBMPC_HARDWARE_CHIPS_VIDEO_TEXT_GLYPH_BYTES \
    (IBMPC_HARDWARE_CHIPS_VIDEO_TEXT_GLYPH_COUNT * IBMPC_HARDWARE_CHIPS_VIDEO_TEXT_GLYPH_ROWS)
#define IBMPC_HARDWARE_CHIPS_VIDEO_TEXT_GLYPH_DEFAULT_BYTES \
    (IBMPC_HARDWARE_CHIPS_VIDEO_TEXT_GLYPH_COUNT * IBMPC_HARDWARE_CHIPS_VIDEO_TEXT_GLYPH_DEFAULT_ROWS)

typedef struct ibmpc_hardware_chips_video_text_timing {
    lib_u32 active_display_ticks;
    lib_u32 horizontal_blank_ticks;
    lib_u32 vertical_retrace_ticks;
} ibmpc_hardware_chips_video_text_timing;

/* Construction-time character generator for non-planar display sources.
 * Planar EGA character generation consumes its live plane-2 VRAM. */
typedef struct ibmpc_hardware_chips_video_text_glyph_config {
    lib_u8 present;
    lib_u8 bytes[IBMPC_HARDWARE_CHIPS_VIDEO_TEXT_GLYPH_DEFAULT_BYTES];
} ibmpc_hardware_chips_video_text_glyph_config;

typedef struct ibmpc_hardware_chips_video_ega_sequencer_config {
    lib_u32 aperture_base;
    lib_u32 aperture_bytes;
    lib_u8 reset;
    lib_u8 clocking_mode;
    lib_u8 map_mask;
    lib_u8 memory_mode;
    lib_u8 planar_ega;
} ibmpc_hardware_chips_video_ega_sequencer_config;

typedef enum ibmpc_hardware_chips_video_ega_personality {
    IBMPC_HARDWARE_CHIPS_VIDEO_EGA_PERSONALITY_GENERIC = 0,
} ibmpc_hardware_chips_video_ega_personality;

typedef struct ibmpc_hardware_chips_video_ega_controller_config {
    lib_u8 graphics[IBMPC_HARDWARE_CHIPS_VIDEO_EGA_GRAPHICS_REGISTER_COUNT];
    lib_u8 attribute[IBMPC_HARDWARE_CHIPS_VIDEO_EGA_ATTRIBUTE_REGISTER_COUNT];
} ibmpc_hardware_chips_video_ega_controller_config;

typedef enum ibmpc_hardware_chips_video_kind {
    IBMPC_HARDWARE_CHIPS_VIDEO_KIND_TEXT,
    IBMPC_HARDWARE_CHIPS_VIDEO_KIND_CGA_320X200X4,
    IBMPC_HARDWARE_CHIPS_VIDEO_KIND_CGA_640X200X2,
    IBMPC_HARDWARE_CHIPS_VIDEO_KIND_EGA_320X200X16,
    IBMPC_HARDWARE_CHIPS_VIDEO_KIND_EGA_640X200X16,
    IBMPC_HARDWARE_CHIPS_VIDEO_KIND_EGA_640X350X16,
    IBMPC_HARDWARE_CHIPS_VIDEO_KIND_VGA_320X200X256,
    /* Pixel-exact alphanumeric scanout; guest mode remains text. */
    IBMPC_HARDWARE_CHIPS_VIDEO_KIND_TEXT_PIXELS,
    /* Bounded standard-VGA planar compatibility capture. */
    IBMPC_HARDWARE_CHIPS_VIDEO_KIND_VGA_PLANAR16
} ibmpc_hardware_chips_video_kind;

typedef struct ibmpc_hardware_chips_video_snapshot {
    ibmpc_hardware_chips_video_kind kind;
    lib_u16 columns;
    lib_u16 rows;
    /* Current CRTC character-cell scan-line count, not a font-asset default. */
    lib_u8 text_cell_height;
    lib_u8 cursor_top;
    lib_u8 cursor_bottom;
    /* Text coordinates are column then row, relative to display start. */
    lib_u8 cursor_x;
    lib_u8 cursor_y;
    lib_bool cursor_enabled;
    lib_bool cursor_visible; /* Current hardware phase, including enable. */
    lib_i32 buffer_changed;
    lib_i32 cursor_changed;
    lib_u8 text_glyphs_present;
    /* Supplied bitmap height; zero defaults to the normalized asset height. */
    lib_u8 text_glyph_height;
    lib_u8 text_glyphs[IBMPC_HARDWARE_CHIPS_VIDEO_TEXT_GLYPH_BYTES];
    /* Attribute bit 3 selects the copied secondary glyph bank when enabled. */
    lib_bool text_font_selection;
    /* 7 suppresses foreground intensity; 15 or zero preserves all four bits. */
    lib_u8 text_foreground_mask;
    lib_u8 secondary_text_glyphs[IBMPC_HARDWARE_CHIPS_VIDEO_TEXT_GLYPH_BYTES];
    lib_u8 characters[IBMPC_HARDWARE_CHIPS_VIDEO_MAX_COLUMNS * IBMPC_HARDWARE_CHIPS_VIDEO_MAX_ROWS];
    lib_u8 attributes[IBMPC_HARDWARE_CHIPS_VIDEO_MAX_COLUMNS * IBMPC_HARDWARE_CHIPS_VIDEO_MAX_ROWS];
    lib_u16 pixel_width;
    lib_u16 pixel_height;
    lib_u8 pixels[IBMPC_HARDWARE_CHIPS_VIDEO_PIXEL_CAPACITY];
    lib_u32 palette_rgb[IBMPC_HARDWARE_CHIPS_VIDEO_PALETTE_ENTRIES];
} ibmpc_hardware_chips_video_snapshot;

/* A copied-frame consumer may acknowledge this opaque generation only after a
 * successful publish.  VADP offers it only when it owns and observes every
 * input to the selected frame (CGA/text VRAM, EGA planar, or VGA chain-4).
 * Other display paths retain normal capture. */
typedef struct ibmpc_hardware_chips_video_snapshot_observation {
    lib_u64 generation;
    lib_u8 generation_reliable;
    lib_u8 capture_required;
} ibmpc_hardware_chips_video_snapshot_observation;

#endif
