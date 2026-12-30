#ifndef DLL_RAIDENII_CORE_VIDEO_H
#define DLL_RAIDENII_CORE_VIDEO_H

#include "lib/types/scalar_interface.h"
#include "dll-raidenii/core/graphics_interface.h"
#include "dll-raidenii/core/sprite_buffer_interface.h"

enum {
    DLL_RAIDENII_CORE_VIDEO_CRTC_BYTES = 0x50u,
    DLL_RAIDENII_CORE_VIDEO_CRTC_READABLE_BYTES = 0x40u,
    DLL_RAIDENII_CORE_VIDEO_PALETTE_WORDS = 2048u,
    DLL_RAIDENII_CORE_VIDEO_TILEMAP_WORDS = 0x1400u,
    DLL_RAIDENII_CORE_VIDEO_CHARACTERS_OFFSET = 0u,
    DLL_RAIDENII_CORE_VIDEO_BACKGROUND_1_OFFSET =
        DLL_RAIDENII_CORE_VIDEO_CHARACTERS_OFFSET + DLL_RAIDENII_CORE_CHARACTER_IMAGE_BYTES,
    DLL_RAIDENII_CORE_VIDEO_BACKGROUND_2_OFFSET =
        DLL_RAIDENII_CORE_VIDEO_BACKGROUND_1_OFFSET + DLL_RAIDENII_CORE_BACKGROUND_IMAGE_BYTES,
    DLL_RAIDENII_CORE_VIDEO_SPRITE_SOURCE_1_OFFSET =
        DLL_RAIDENII_CORE_VIDEO_BACKGROUND_2_OFFSET + DLL_RAIDENII_CORE_BACKGROUND_IMAGE_BYTES,
    DLL_RAIDENII_CORE_VIDEO_SPRITE_SOURCE_2_OFFSET =
        DLL_RAIDENII_CORE_VIDEO_SPRITE_SOURCE_1_OFFSET + DLL_RAIDENII_CORE_SPRITE_IMAGE_BYTES,
    DLL_RAIDENII_CORE_VIDEO_SPRITE_SOURCE_3_OFFSET =
        DLL_RAIDENII_CORE_VIDEO_SPRITE_SOURCE_2_OFFSET + DLL_RAIDENII_CORE_SPRITE_IMAGE_BYTES,
    DLL_RAIDENII_CORE_VIDEO_SPRITE_SOURCE_4_OFFSET =
        DLL_RAIDENII_CORE_VIDEO_SPRITE_SOURCE_3_OFFSET + DLL_RAIDENII_CORE_SPRITE_IMAGE_BYTES,
    DLL_RAIDENII_CORE_VIDEO_SPRITE_STREAM_OFFSET =
        DLL_RAIDENII_CORE_VIDEO_SPRITE_SOURCE_1_OFFSET,
    DLL_RAIDENII_CORE_VIDEO_SPRITE_STREAM_BYTES = 4u * DLL_RAIDENII_CORE_SPRITE_IMAGE_BYTES,
    DLL_RAIDENII_CORE_VIDEO_GRAPHICS_IMAGE_BYTES =
        DLL_RAIDENII_CORE_VIDEO_SPRITE_STREAM_OFFSET + DLL_RAIDENII_CORE_VIDEO_SPRITE_STREAM_BYTES
};

/* L2 raster: 8 MHz pixels, 512 pixels/line, 282 lines/frame and
 * 240 visible lines, on the Board's nominal 16 MHz CPU tick axis. */
typedef struct dll_raidenii_core_video {
    lib_u32 raster_tick;
    lib_u16 sprite_flags;
    lib_u64 crtc_byte_writes;
    lib_u64 sprite_flag_byte_writes;
    lib_u64 palette_commits;
    lib_u64 tilemap_commits;
    lib_u8 crtc_registers[DLL_RAIDENII_CORE_VIDEO_CRTC_BYTES];
    lib_u16 palette[DLL_RAIDENII_CORE_VIDEO_PALETTE_WORDS];
    lib_u16 tilemap[DLL_RAIDENII_CORE_VIDEO_TILEMAP_WORDS];
    lib_u8 *graphics_images;
} dll_raidenii_core_video;

void dll_raidenii_core_video_reset(dll_raidenii_core_video *video);
lib_u64 dll_raidenii_core_video_ticks_until_vblank(const dll_raidenii_core_video *video);
lib_bool dll_raidenii_core_video_advance(dll_raidenii_core_video *video, lib_u64 ticks);

/* L2 sprite-control latch: byte offset 0 is the low V30 byte and offset 1
 * is the high byte. Bit 15 is retained for the later decoder boundary. */
lib_status dll_raidenii_core_video_sprite_flags_write(dll_raidenii_core_video *video,
    lib_u8 byte_offset, lib_u8 value);

/* L2 CRTC register file. The Board maps byte offsets 0x00--0x4f at 600h;
 * its first 0x40 bytes alone are readable through the Board bus. */
lib_status dll_raidenii_core_video_crtc_read(const dll_raidenii_core_video *video,
    lib_u8 byte_offset, lib_u8 *out_value);
lib_status dll_raidenii_core_video_crtc_write(dll_raidenii_core_video *video,
    lib_u8 byte_offset, lib_u8 value);

/* The selected COP mode supplies exactly one complete 2048-word private
 * palette image. Video owns the committed image. */
lib_status dll_raidenii_core_video_palette_load(dll_raidenii_core_video *video,
    const lib_u16 *words, lib_size word_count);

/* L2 RGB555 interpretation for the later native-frame owner. This lookup
 * does not establish the selected board's physical palette accuracy. */
lib_status dll_raidenii_core_video_palette_color(const dll_raidenii_core_video *video,
    lib_u16 index, lib_u32 *out_color);

/* The selected COP mode supplies exactly one complete raw tilemap image.
 * Video retains it unchanged until a later tile decoder owns interpretation. */
lib_status dll_raidenii_core_video_tilemap_load(dll_raidenii_core_video *video,
    const lib_u16 *words, lib_size word_count);

/* Video copies the four 16-bit sprite sources into two private 32-bit
 * little-endian word-lane regions. The caller may release every source after
 * success; this boundary does not decrypt or decode sprite data. */
lib_status dll_raidenii_core_video_graphics_images_load(dll_raidenii_core_video *video,
    const lib_u8 *characters, const lib_u8 *background_1, const lib_u8 *background_2,
    const lib_u8 *sprites_1, const lib_u8 *sprites_2, const lib_u8 *sprites_3,
    const lib_u8 *sprites_4);
void dll_raidenii_core_video_graphics_images_release(dll_raidenii_core_video *video);

/* L2 renderer: composes active-low CRTC tile layers and the optional latched
 * sprite source. The Sprite Buffer remains the only object-RAM owner; NULL
 * selects the existing tile-only Core test path. The caller owns the
 * exactly-sized RGB32 destination. */
lib_status dll_raidenii_core_video_frame_copy(const dll_raidenii_core_video *video,
    lib_u8 tile_bank_01, lib_u16 tile_bank_2,
    const dll_raidenii_core_sprite_buffer *sprite_buffer, lib_u32 *out_pixels,
    lib_size pixel_count);

#endif
