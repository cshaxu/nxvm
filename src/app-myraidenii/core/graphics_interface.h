#ifndef MYRAIDENII_CORE_GRAPHICS_INTERFACE_H
#define MYRAIDENII_CORE_GRAPHICS_INTERFACE_H

#include "lib/types/scalar_interface.h"

/* Immutable selected-set graphics role sizes and the complete RGB32 Board
 * output geometry. They do not describe a decoded tile or palette format. */
enum {
    /* Complete RGB32 Board output geometry for Machine frame adaptation. */
    MYRAIDENII_CORE_GRAPHICS_FRAME_WIDTH = 320u,
    MYRAIDENII_CORE_GRAPHICS_FRAME_HEIGHT = 240u,
    MYRAIDENII_CORE_GRAPHICS_FRAME_PIXELS =
        MYRAIDENII_CORE_GRAPHICS_FRAME_WIDTH * MYRAIDENII_CORE_GRAPHICS_FRAME_HEIGHT,
    MYRAIDENII_CORE_CHARACTER_IMAGE_BYTES = 0x20000u,
    MYRAIDENII_CORE_BACKGROUND_IMAGE_BYTES = 0x200000u,
    MYRAIDENII_CORE_SPRITE_IMAGE_BYTES = 0x200000u,
    MYRAIDENII_CORE_CHARACTER_WIDTH = 8u,
    MYRAIDENII_CORE_CHARACTER_HEIGHT = 8u,
    MYRAIDENII_CORE_CHARACTER_BYTES = 32u,
    MYRAIDENII_CORE_BACKGROUND_WIDTH = 16u,
    MYRAIDENII_CORE_BACKGROUND_HEIGHT = 16u,
    MYRAIDENII_CORE_BACKGROUND_BYTES = 128u,
    MYRAIDENII_CORE_SPRITE_WIDTH = 16u,
    MYRAIDENII_CORE_SPRITE_HEIGHT = 16u,
    MYRAIDENII_CORE_SPRITE_BYTES = 128u,
    MYRAIDENII_CORE_BACKGROUND_IMAGE_TILE_COUNT =
        MYRAIDENII_CORE_BACKGROUND_IMAGE_BYTES / MYRAIDENII_CORE_BACKGROUND_BYTES,
    MYRAIDENII_CORE_SPRITE_STREAM_TILE_COUNT =
        (4u * MYRAIDENII_CORE_SPRITE_IMAGE_BYTES) / MYRAIDENII_CORE_SPRITE_BYTES
};

/* L2 graphics layout: character and background images are independently
 * decoded 4bpp images. The selected sprite stream is decrypted once by Video
 * and then read as packed low-nibble-first 16 by 16 four-bit tiles. */
lib_status myraidenii_core_graphics_character_pixel(const lib_u8 *image,
    lib_u32 character, lib_u8 x, lib_u8 y, lib_u8 *out_pixel);
lib_status myraidenii_core_graphics_background_pixel(const lib_u8 *image_1,
    const lib_u8 *image_2, lib_u32 tile, lib_u8 x, lib_u8 y, lib_u8 *out_pixel);
lib_status myraidenii_core_graphics_sprite_pixel(const lib_u8 *stream,
    lib_u32 tile, lib_u8 x, lib_u8 y, lib_u8 *out_pixel);

#endif
