/* Copyright 2012-2026 Neko. */
#include "video_test.h"
#include "lib/types/test_interface.h"

static void nxvm_hardware_test_chips_video_set_crtc(nxvm_hardware_chips_video_device *video, lib_u8 index, lib_u8 value)
{
    nxvm_hardware_test_chips_video_test_write(video, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_INDEX, index);
    nxvm_hardware_test_chips_video_test_write(video, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_DATA, value);
}

static void nxvm_hardware_test_chips_video_check_compare(nxvm_hardware_chips_video_device *video)
{
    const lib_u32 base = NXVM_HARDWARE_CHIPS_VIDEO_EGA_APERTURE_BASE;
    lib_u8 value;
    /* Write mode 2 expands the low nibble under a single pixel mask.
     * Read mode 1 with no participating planes must still load latches. */
    nxvm_hardware_test_chips_video_test_write(video, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_INDEX, 5u);
    nxvm_hardware_test_chips_video_test_write(video, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_DATA, 0x0au);
    nxvm_hardware_test_chips_video_test_write(video, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_INDEX, 8u);
    nxvm_hardware_test_chips_video_test_write(video, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_DATA, 0x40u);
    lib_test_assert(nxvm_hardware_test_chips_video_test_planar_read(video, base, &value) && value == 0xffu);
    lib_test_assert(nxvm_hardware_test_chips_video_test_planar_write(video, base, 2u));
    nxvm_hardware_test_chips_video_test_write(video, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_INDEX, 7u);
    nxvm_hardware_test_chips_video_test_write(video, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_DATA, 2u);
    /* Plane 1 includes the retained first pixel and newly set second pixel. */
    lib_test_assert(nxvm_hardware_test_chips_video_test_planar_read(video, base, &value) && value == 0x3fu);
}

static void nxvm_hardware_test_chips_video_check_stencil(nxvm_hardware_chips_video_device *video)
{
    /* The comparison read left colors F,2 in the first two latched pixels.
     * Rotate 63h right once, then mask B1h to 30h. Enable Set/Reset is off. */
    nxvm_hardware_test_chips_video_test_write(video, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_INDEX, 0u);
    nxvm_hardware_test_chips_video_test_write(video, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_DATA, 10u);
    nxvm_hardware_test_chips_video_test_write(video, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_INDEX, 1u);
    nxvm_hardware_test_chips_video_test_write(video, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_DATA, 0u);
    nxvm_hardware_test_chips_video_test_write(video, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_INDEX, 3u);
    nxvm_hardware_test_chips_video_test_write(video, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_DATA, 1u);
    nxvm_hardware_test_chips_video_test_write(video, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_INDEX, 5u);
    nxvm_hardware_test_chips_video_test_write(video, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_DATA, 0x0bu);
    nxvm_hardware_test_chips_video_test_write(video, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_INDEX, 8u);
    nxvm_hardware_test_chips_video_test_write(video, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_DATA, 0x30u);
    lib_test_assert(nxvm_hardware_test_chips_video_test_planar_write(video, NXVM_HARDWARE_CHIPS_VIDEO_EGA_APERTURE_BASE, 0x63u));
}

lib_i32 main(void)
{
    const nxvm_hardware_chips_video_ega_sequencer_config sequencer = {
        NXVM_HARDWARE_CHIPS_VIDEO_EGA_APERTURE_BASE, NXVM_HARDWARE_CHIPS_VIDEO_EGA_APERTURE_BYTES,
        3u, 1u, 15u, 6u, LIB_TRUE
    };
    const nxvm_hardware_chips_video_ega_controller_config controllers = {
        { [6] = 5u, [8] = 0xffu },
        { [15] = 0x3fu, [16] = 1u, [18] = 15u }
    };
    static nxvm_hardware_chips_video_snapshot snapshot;
    nxvm_hardware_chips_video_device *video;
    lib_test_assert(nxvm_hardware_chips_video_create(&video) == LIB_STATUS_OK);
    lib_test_assert(nxvm_hardware_chips_video_configure_ega_sequencer(video, &sequencer) == LIB_STATUS_OK);
    lib_test_assert(nxvm_hardware_chips_video_configure_ega_controllers(video, &controllers) == LIB_STATUS_OK);
    lib_test_assert(nxvm_hardware_chips_video_configure_vga(video) == LIB_STATUS_OK);
    nxvm_hardware_test_chips_video_test_write(video, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_EXTERNAL_CONTROL, 3u);
    nxvm_hardware_test_chips_video_set_crtc(video, 1u, 0x4fu);
    nxvm_hardware_test_chips_video_set_crtc(video, 7u, 0x3eu);
    nxvm_hardware_test_chips_video_set_crtc(video, 9u, 0x40u);
    nxvm_hardware_test_chips_video_set_crtc(video, 0x12u, 0xdfu);
    nxvm_hardware_test_chips_video_set_crtc(video, 0x13u, 40u);
    nxvm_hardware_test_chips_video_set_crtc(video, 0x17u, 0xe3u);
    nxvm_hardware_test_chips_video_set_crtc(video, 0x18u, 0xffu);
    nxvm_hardware_test_chips_video_test_write(video, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_DAC_WRITE_INDEX, 0x3fu);
    nxvm_hardware_test_chips_video_test_write(video, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_DAC_DATA, 63u);
    nxvm_hardware_test_chips_video_test_write(video, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_DAC_DATA, 0u);
    nxvm_hardware_test_chips_video_test_write(video, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_DAC_DATA, 21u);
    lib_test_assert(nxvm_hardware_test_chips_video_test_planar_write(video, NXVM_HARDWARE_CHIPS_VIDEO_EGA_APERTURE_BASE, 0x80u));
    lib_test_assert(nxvm_hardware_test_chips_video_test_planar_write(video, NXVM_HARDWARE_CHIPS_VIDEO_EGA_APERTURE_BASE +
        480u * 80u - 1u, 1u));
    for (lib_u32 byte = 0u; byte < 256u; ++byte)
        lib_test_assert(nxvm_hardware_test_chips_video_test_planar_write(video, NXVM_HARDWARE_CHIPS_VIDEO_EGA_APERTURE_BASE +
            1u + byte, (lib_u8)byte));
    nxvm_hardware_test_chips_video_check_compare(video);
    nxvm_hardware_test_chips_video_check_stencil(video);
    /* Mode 1 copies the earlier read latches, ignoring the rotated stencil,
     * bit mask and CPU byte. Only planes 1 and 2 are enabled. */
    nxvm_hardware_test_chips_video_test_write(video, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_INDEX, 5u);
    nxvm_hardware_test_chips_video_test_write(video, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_DATA, 1u);
    nxvm_hardware_test_chips_video_test_write(video, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_SEQUENCER_INDEX, 2u);
    nxvm_hardware_test_chips_video_test_write(video, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_SEQUENCER_DATA, 6u);
    lib_test_assert(nxvm_hardware_test_chips_video_test_planar_write(video, NXVM_HARDWARE_CHIPS_VIDEO_EGA_APERTURE_BASE + 300u, 0u));
    lib_test_assert(nxvm_hardware_chips_video_capture_snapshot_from(video, LIB_NULL, &snapshot) == LIB_STATUS_OK);
    lib_test_assert(snapshot.kind == NXVM_HARDWARE_CHIPS_VIDEO_KIND_VGA_PLANAR16 && snapshot.buffer_changed);
    lib_test_assert(snapshot.pixel_width == 640u && snapshot.pixel_height == 480u);
    lib_test_assert(snapshot.pixels[2400] == 6u && snapshot.pixels[2401] == 2u);
    lib_test_assert(snapshot.pixels[0] == 15u && snapshot.pixels[1] == 2u);
    lib_test_assert(snapshot.pixels[2] == 10u && snapshot.pixels[3] == 10u);
    lib_test_assert(snapshot.pixels[4] == 0u && snapshot.pixels[7] == 0u);
    lib_test_assert(snapshot.pixels[640u * 480u - 1u] == 15u);
    for (lib_u32 byte = 0u; byte < 256u; ++byte)
        for (lib_u32 dot = 0u; dot < 8u; ++dot)
            lib_test_assert(snapshot.pixels[8u + byte * 8u + dot] ==
                ((byte & (0x80u >> dot)) ? 15u : 0u));
    lib_test_assert(snapshot.palette_rgb[15] == 0xff0055u);
    lib_u32 rgb[NXVM_HARDWARE_CHIPS_VIDEO_PALETTE_ENTRIES];
    nxvm_hardware_chips_video_copy_dac(video, rgb);
    lib_test_assert(rgb[0x3f] == snapshot.palette_rgb[15]);
    lib_test_assert(nxvm_hardware_chips_video_capture_snapshot_from(video, LIB_NULL, &snapshot) == LIB_STATUS_OK);
    lib_test_assert(!snapshot.buffer_changed);
    static lib_u8 bank[65536];
    const lib_u8 pattern = 0x57u;
    lib_u8 result = 0;
    nxvm_hardware_chips_video_set_window(video, bank);
    lib_test_assert(nxvm_hardware_chips_video_memory_write(video, NXVM_HARDWARE_CHIPS_VIDEO_MEMORY_PLANAR,
        0xaffffu, &pattern, 1u) == LIB_STATUS_OK && bank[65535] == pattern);
    lib_test_assert(nxvm_hardware_chips_video_memory_query(video, NXVM_HARDWARE_CHIPS_VIDEO_MEMORY_PLANAR,
        0xaffffu, 2u, LIB_TRUE) == LIB_STATUS_UNSUPPORTED);
    lib_test_assert(nxvm_hardware_chips_video_memory_inspect(video, NXVM_HARDWARE_CHIPS_VIDEO_MEMORY_PLANAR,
        0xaffffu, &result, 1u) == LIB_STATUS_OK && result == pattern);
    nxvm_hardware_chips_video_set_window(video, LIB_NULL);
    lib_test_assert(nxvm_hardware_chips_video_capture_snapshot_from(video, LIB_NULL, &snapshot) == LIB_STATUS_OK);
    lib_test_assert(!snapshot.buffer_changed);
    /* During mode 12h to text, AC13h may change before the clock and
     * the graphics controller. The nine-dot reset must not shift VRAM. */
    (void)nxvm_hardware_test_chips_video_test_read(video, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_STATUS);
    nxvm_hardware_test_chips_video_test_write(video, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_ATTRIBUTE, 0x33u);
    nxvm_hardware_test_chips_video_test_write(video, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_ATTRIBUTE, 8u);
    nxvm_hardware_test_chips_video_test_write(video, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_SEQUENCER_INDEX, 1u);
    nxvm_hardware_test_chips_video_test_write(video, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_SEQUENCER_DATA, 0u);
    lib_test_assert(nxvm_hardware_chips_video_capture_snapshot_from(video, LIB_NULL, &snapshot) == LIB_STATUS_OK);
    lib_test_assert(snapshot.kind == NXVM_HARDWARE_CHIPS_VIDEO_KIND_VGA_PLANAR16);
    lib_test_assert(snapshot.pixels[0] == 15u && snapshot.pixels[1] == 2u);
    lib_test_assert(snapshot.pixels[640u * 480u - 1u] == 15u);
    nxvm_hardware_chips_video_destroy(video);
    return 0;
}
