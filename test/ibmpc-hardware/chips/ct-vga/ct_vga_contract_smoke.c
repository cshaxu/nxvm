#include "ibmpc-hardware/chips/ct-vga/ct_vga_interface.h"
#include "lib/types/test_interface.h"

static lib_status ibmpc_hardware_test_chips_ct_vga_write_indexed(ibmpc_hardware_chips_ct_vga_device *chip, lib_u16 index_port,
    lib_u16 data_port, lib_u8 index, lib_u8 value)
{
    if (ibmpc_hardware_chips_ct_vga_vga_write(chip, index_port, index) != LIB_STATUS_OK)
        return LIB_STATUS_INTERNAL_ERROR;
    return ibmpc_hardware_chips_ct_vga_vga_write(chip, data_port, value);
}

static lib_status ibmpc_hardware_test_chips_ct_vga_write_attribute(ibmpc_hardware_chips_ct_vga_device *chip, lib_u8 index, lib_u8 value)
{
    lib_u8 status;

    if (ibmpc_hardware_chips_ct_vga_vga_read(chip, 0x03dau, &status) != LIB_STATUS_OK)
        return LIB_STATUS_INTERNAL_ERROR;
    return ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03c0u, 0x03c0u, index, value);
}

static lib_status ibmpc_hardware_test_chips_ct_vga_write_color(ibmpc_hardware_chips_ct_vga_device *chip, lib_u8 index,
    lib_u8 red, lib_u8 green, lib_u8 blue)
{
    if (ibmpc_hardware_chips_ct_vga_vga_write(chip, 0x03c8u, index) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_vga_write(chip, 0x03c9u, red) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_vga_write(chip, 0x03c9u, green) != LIB_STATUS_OK)
        return LIB_STATUS_INTERNAL_ERROR;
    return ibmpc_hardware_chips_ct_vga_vga_write(chip, 0x03c9u, blue);
}

static void ibmpc_hardware_test_chips_ct_vga_verify_planar(ibmpc_hardware_chips_ct_vga_device *chip)
{
    const lib_u8 source[4] = {0x0fu, 0x33u, 0x55u, 0xffu};
    const lib_u8 modes[5] = {1u, 0u, 2u, 3u, 0u};
    const lib_u8 rotate[5] = {0x1fu, 0x19u, 0x08u, 0x19u, 0x10u};
    const lib_u8 masks[5] = {0u, 0xf0u, 0x3cu, 0xf0u, 0xffu};
    const lib_u8 inputs[5] = {0u, 0x96u, 5u, 0x81u, 0x96u};
    const lib_u8 expected[5][4] = {
        {0x0fu, 0x33u, 0x55u, 0xffu},
        {0xffu, 0x73u, 0xa5u, 0xbfu},
        {0x0fu, 0x03u, 0x55u, 0xc3u},
        {0x0fu, 0xf3u, 0x55u, 0x3fu},
        {0xffu, 0xb7u, 0xffu, 0xffu}
    };
    lib_u8 value;

    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03ceu, 0x03cfu, 6u, 5u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03c4u, 0x03c5u, 4u, 6u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03c4u, 0x03c5u, 2u, 15u) == LIB_STATUS_OK);
    for (lib_u8 plane = 0u; plane < 4u; ++plane)
        lib_test_assert(ibmpc_hardware_chips_ct_vga_vram_write(chip,
            plane * (IBMPC_HARDWARE_CHIPS_CT_VGA_VRAM_BYTES / 4u) + 0x100u, &source[plane], 1u) == LIB_STATUS_OK);
    for (lib_u8 test = 0u; test < 5u; ++test) {
        lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03ceu, 0x03cfu, 5u, 0u) == LIB_STATUS_OK);
        lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03ceu, 0x03cfu, 4u, 2u) == LIB_STATUS_OK);
        lib_test_assert(ibmpc_hardware_chips_ct_vga_memory_read(chip, 0xa0100u, &value, 1u,
            LIB_FALSE) == LIB_STATUS_OK && value == 0x55u);
        /* Inspection must not replace the latches used by the next write. */
        lib_test_assert(ibmpc_hardware_chips_ct_vga_memory_read(chip, 0xa0300u, &value, 1u,
            LIB_TRUE) == LIB_STATUS_OK && value == 0u);
        lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03ceu, 0x03cfu, 0u,
            test == 3u ? 10u : 5u) == LIB_STATUS_OK);
        lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03ceu, 0x03cfu, 1u, 5u) == LIB_STATUS_OK);
        lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03ceu, 0x03cfu, 3u, rotate[test]) == LIB_STATUS_OK);
        lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03ceu, 0x03cfu, 5u, modes[test]) == LIB_STATUS_OK);
        lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03ceu, 0x03cfu, 8u, masks[test]) == LIB_STATUS_OK);
        lib_test_assert(ibmpc_hardware_chips_ct_vga_memory_write(chip, 0xa0200u, &inputs[test], 1u) == LIB_STATUS_OK);
        for (lib_u8 plane = 0u; plane < 4u; ++plane)
            lib_test_assert(ibmpc_hardware_chips_ct_vga_vram_read(chip,
                plane * (IBMPC_HARDWARE_CHIPS_CT_VGA_VRAM_BYTES / 4u) + 0x200u,
                &value, 1u) == LIB_STATUS_OK && value == expected[test][plane]);
    }
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03ceu, 0x03cfu, 2u, 5u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03ceu, 0x03cfu, 7u, 7u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03ceu, 0x03cfu, 5u, 8u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_chips_ct_vga_memory_read(chip, 0xa0100u, &value, 1u,
        LIB_FALSE) == LIB_STATUS_OK && value == 4u);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03ceu, 0x03cfu, 7u, 0u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_chips_ct_vga_memory_read(chip, 0xa0100u, &value, 1u,
        LIB_TRUE) == LIB_STATUS_OK && value == 0xffu);
    /* Odd/even keeps the read-map high bit and writes both selected pairs. */
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03ceu, 0x03cfu, 5u, 0x10u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03ceu, 0x03cfu, 4u, 2u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_chips_ct_vga_memory_read(chip, 0xa0201u, &value, 1u,
        LIB_TRUE) == LIB_STATUS_OK && value == 0xffu);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03ceu, 0x03cfu, 0u, 0u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03ceu, 0x03cfu, 1u, 0u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03ceu, 0x03cfu, 3u, 0u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03ceu, 0x03cfu, 8u, 0xffu) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03c4u, 0x03c5u, 4u, 2u) == LIB_STATUS_OK);
    value = 0x5au;
    lib_test_assert(ibmpc_hardware_chips_ct_vga_memory_write(chip, 0xa0401u, &value, 1u) == LIB_STATUS_OK);
    for (lib_u8 plane = 0u; plane < 4u; ++plane)
        lib_test_assert(ibmpc_hardware_chips_ct_vga_vram_read(chip,
            plane * (IBMPC_HARDWARE_CHIPS_CT_VGA_VRAM_BYTES / 4u) + 0x200u,
            &value, 1u) == LIB_STATUS_OK &&
                value == ((plane & 1u) != 0u ? 0x5au : expected[4][plane]));
    /* Chain-4 still obeys Map Mask, including a disabled addressed plane. */
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03c4u, 0x03c5u, 4u, 14u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03c4u, 0x03c5u, 2u, 4u) == LIB_STATUS_OK);
    value = 0xc3u;
    lib_test_assert(ibmpc_hardware_chips_ct_vga_memory_write(chip, 0xa0802u, &value, 1u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_chips_ct_vga_memory_write(chip, 0xa0803u, &value, 1u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_chips_ct_vga_memory_read(chip, 0xa0802u, &value, 1u,
        LIB_FALSE) == LIB_STATUS_OK && value == 0xc3u);
    lib_test_assert(ibmpc_hardware_chips_ct_vga_memory_read(chip, 0xa0803u, &value, 1u,
        LIB_FALSE) == LIB_STATUS_OK && value == 0x5au);
}

static void ibmpc_hardware_test_chips_ct_vga_verify_65510_banks(void)
{
    const lib_u8 pair[] = {0x39u, 0xa6u};
    const lib_u32 split[] = {0xb0000u, 0xa8000u};
    ibmpc_hardware_chips_ct_vga_device *chip = LIB_NULL;
    lib_u8 value = 0u;
    lib_u8 readback[sizeof(pair)];

    lib_test_assert(ibmpc_hardware_chips_ct_vga_create(IBMPC_HARDWARE_CHIPS_CT_VGA_65510, &chip) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_chips_ct_vga_vga_read(chip, 0x03d4u, &value) == LIB_STATUS_OK &&
        value == 0u);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 0xe9u, 15u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_chips_ct_vga_vga_read(chip, 0x03d4u, &value) == LIB_STATUS_OK &&
        value == 9u);
    lib_test_assert(ibmpc_hardware_chips_ct_vga_vga_read(chip, 0x03d5u, &value) == LIB_STATUS_OK &&
        value == 15u);
    lib_test_assert(ibmpc_hardware_chips_ct_vga_extension_write(chip,
        IBMPC_HARDWARE_CHIPS_CT_VGA_EXTENSION_DATA_PORT, 0xffu) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_chips_ct_vga_extension_read(chip,
        IBMPC_HARDWARE_CHIPS_CT_VGA_EXTENSION_DATA_PORT, &value) == LIB_STATUS_OK && value == 0x90u);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03c4u, 0x03c5u, 2u, 1u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03c4u, 0x03c5u, 4u, 4u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03ceu, 0x03cfu, 8u, 0xffu) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d6u, 0x03d7u, 0x10u, 0x20u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d6u, 0x03d7u, 0x11u, 0x40u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d6u, 0x03d7u, 0x0bu, 0xebu) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_chips_ct_vga_extension_read(chip, 0x03d7u,
        &value) == LIB_STATUS_OK && value == 3u);
    for (lib_u8 map = 0u; map < 2u; ++map) {
        const lib_u32 low_last = 0x8000u + (split[map] - 0xa0000u) - 1u;

        lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03ceu, 0x03cfu, 6u,
            (lib_u8)(map << 2u)) == LIB_STATUS_OK);
        lib_test_assert(ibmpc_hardware_chips_ct_vga_memory_write(chip, split[map] - 1u,
            pair, sizeof(pair)) == LIB_STATUS_OK);
        lib_test_assert(ibmpc_hardware_chips_ct_vga_vram_read(chip, low_last, &value, 1u) ==
            LIB_STATUS_OK && value == pair[0]);
        lib_test_assert(ibmpc_hardware_chips_ct_vga_vram_read(chip, 0x10000u, &value, 1u) ==
            LIB_STATUS_OK && value == pair[1]);
        lib_test_assert(ibmpc_hardware_chips_ct_vga_memory_read(chip, split[map] - 1u,
            readback, sizeof(readback), LIB_FALSE) == LIB_STATUS_OK &&
            readback[0] == pair[0] && readback[1] == pair[1]);
    }
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03c4u, 0x03c5u, 2u, 15u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d6u, 0x03d7u, 0x0bu, 5u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_chips_ct_vga_memory_write(chip, 0xa0003u, pair, sizeof(pair)) ==
        LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_chips_ct_vga_vram_read(chip,
        3u * (IBMPC_HARDWARE_CHIPS_CT_VGA_VRAM_BYTES / 4u) + 0x8000u, &value, 1u) ==
        LIB_STATUS_OK && value == pair[0]);
    lib_test_assert(ibmpc_hardware_chips_ct_vga_vram_read(chip, 0x8001u, &value, 1u) ==
        LIB_STATUS_OK && value == pair[1]);
    lib_test_assert(ibmpc_hardware_chips_ct_vga_memory_read(chip, 0xa0003u, readback,
        sizeof(readback), LIB_FALSE) == LIB_STATUS_OK &&
        readback[0] == pair[0] && readback[1] == pair[1]);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d6u, 0x03d7u, 0x0bu, 0x10u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_chips_ct_vga_memory_query(chip, 0xa0000u, 1u, LIB_FALSE) ==
        LIB_STATUS_UNSUPPORTED);
    ibmpc_hardware_chips_ct_vga_reset(chip);
    lib_test_assert(ibmpc_hardware_chips_ct_vga_extension_read(chip, 0x03d7u, &value) == LIB_STATUS_OK &&
        value == 0x90u);
    lib_test_assert(ibmpc_hardware_chips_ct_vga_memory_query(chip, 0xa0000u, 1u, LIB_FALSE) ==
        LIB_STATUS_OK);
    ibmpc_hardware_chips_ct_vga_destroy(chip);
}

static void ibmpc_hardware_test_chips_ct_vga_verify_65510_panel(ibmpc_hardware_chips_video_snapshot *snapshot)
{
    ibmpc_hardware_chips_ct_vga_device *chip = LIB_NULL;
    const lib_u8 first_pixel = 0x80u;

    lib_test_assert(ibmpc_hardware_chips_ct_vga_create(IBMPC_HARDWARE_CHIPS_CT_VGA_65510, &chip) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 1u, 79u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 7u, 2u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 18u, 0xdfu) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 19u, 40u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 0x17u, 0x80u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03ceu, 0x03cfu, 6u, 5u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03c0u, 0x03c0u, 0x12u, 15u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03c0u, 0x03c0u, 1u, 1u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_chips_ct_vga_vga_write(chip, 0x03c8u, 1u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_chips_ct_vga_vga_write(chip, 0x03c9u, 0u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_chips_ct_vga_vga_write(chip, 0x03c9u, 0u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_chips_ct_vga_vga_write(chip, 0x03c9u, 63u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_chips_ct_vga_vram_write(chip, 0u, &first_pixel, 1u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_chips_ct_vga_capture_snapshot(chip, 0u, snapshot) == LIB_STATUS_OK &&
        snapshot->pixel_width == 640u && snapshot->pixel_height == 480u &&
        snapshot->pixels[0] == 1u && snapshot->palette_rgb[1] == 0x111111u);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d6u, 0x03d7u, 6u, 0x40u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_chips_ct_vga_capture_snapshot(chip, 0u, snapshot) == LIB_STATUS_OK &&
        snapshot->buffer_changed && snapshot->palette_rgb[1] == 0x444444u);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d6u, 0x03d7u, 0x52u, 8u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_chips_ct_vga_capture_snapshot(chip, 0u, snapshot) == LIB_STATUS_OK &&
        snapshot->buffer_changed && snapshot->palette_rgb[1] == 0u);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d6u, 0x03d7u, 0x52u, 0u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_chips_ct_vga_capture_snapshot(chip, 0u, snapshot) == LIB_STATUS_OK &&
        snapshot->buffer_changed && snapshot->palette_rgb[1] == 0x444444u &&
        snapshot->pixels[0] == 1u);

    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03ceu, 0x03cfu, 6u, 12u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 9u, 15u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d6u, 0x03d7u, 0x0cu, 1u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_chips_ct_vga_vram_write(chip, 0x10000u, "H", 1u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_chips_ct_vga_capture_snapshot(chip, 16u, snapshot) == LIB_STATUS_OK &&
        snapshot->kind == IBMPC_HARDWARE_CHIPS_VIDEO_KIND_TEXT && snapshot->columns == 80u &&
        snapshot->rows == 30u && snapshot->text_glyph_height == 16u &&
        snapshot->characters[0] == first_pixel && !snapshot->cursor_visible);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d6u, 0x03d7u, 0x0eu, 4u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_chips_ct_vga_capture_snapshot(chip, 16u, snapshot) == LIB_STATUS_OK &&
        snapshot->cursor_enabled && snapshot->cursor_visible);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d6u, 0x03d7u, 4u, 4u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_chips_ct_vga_capture_snapshot(chip, 0u, snapshot) == LIB_STATUS_OK &&
        snapshot->characters[0] == 'H');
    ibmpc_hardware_chips_ct_vga_destroy(chip);
}

static void ibmpc_hardware_test_chips_ct_vga_verify_65510_packed_scanout(ibmpc_hardware_chips_video_snapshot *snapshot)
{
    const lib_u8 pixels[] = {0x80u, 0x81u, 0x82u, 0x83u, 0x84u};
    ibmpc_hardware_chips_ct_vga_device *chip = LIB_NULL;

    lib_test_assert(ibmpc_hardware_chips_ct_vga_create(IBMPC_HARDWARE_CHIPS_CT_VGA_65510, &chip) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03c4u, 0x03c5u, 2u, 15u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03c4u, 0x03c5u, 4u, 8u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03ceu, 0x03cfu, 5u, 0x40u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03ceu, 0x03cfu, 6u, 5u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03ceu, 0x03cfu, 8u, 0xffu) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03c0u, 0x03c0u, 0x10u, 0x41u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 1u, 79u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 7u, 2u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 9u, 1u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 13u, 2u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 18u, 0x8fu) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 19u, 40u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 20u, 0x40u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 23u, 0x80u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_chips_ct_vga_memory_write(chip, 0xa0008u,
        pixels, sizeof(pixels)) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_chips_ct_vga_memory_write(chip, 0xa0148u,
        pixels + 1u, 1u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_chips_ct_vga_vga_write(chip, 0x03c8u, pixels[0]) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_chips_ct_vga_vga_write(chip, 0x03c9u, 63u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_chips_ct_vga_vga_write(chip, 0x03c9u, 63u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_chips_ct_vga_vga_write(chip, 0x03c9u, 63u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_chips_ct_vga_capture_snapshot(chip, 0u, snapshot) == LIB_STATUS_OK &&
        snapshot->kind == IBMPC_HARDWARE_CHIPS_VIDEO_KIND_VGA_320X200X256 &&
        snapshot->pixel_width == 320u && snapshot->pixel_height == 200u &&
        snapshot->palette_rgb[pixels[0]] == 0xffffffu &&
        snapshot->pixels[320u] == pixels[1]);
    for (lib_size pixel = 0u; pixel < sizeof(pixels); ++pixel)
        lib_test_assert(snapshot->pixels[pixel] == pixels[pixel]);
    ibmpc_hardware_chips_ct_vga_destroy(chip);
}

int main(void)
{
    ibmpc_hardware_chips_ct_vga_device *chip = LIB_NULL;
    ibmpc_hardware_chips_video_snapshot snapshot = {0};
    lib_u8 value = 0u;
    lib_u8 write = 0xa5u;
    lib_u8 glyph = 0x81u;
    lib_i32 failed = 0;
    const lib_u32 bases[4] = {0xa0000u, 0xa0000u, 0xb0000u, 0xb8000u};
    const lib_size capacities[4] = {0x20000u, 0x10000u, 0x8000u, 0x8000u};

    failed |= ibmpc_hardware_chips_ct_vga_create(IBMPC_HARDWARE_CHIPS_CT_VGA_65535, LIB_NULL) !=
        LIB_STATUS_INVALID_ARGUMENT ||
        ibmpc_hardware_chips_ct_vga_create(IBMPC_HARDWARE_CHIPS_CT_VGA_65535, &chip) != LIB_STATUS_OK ||
        chip == LIB_NULL ||
        ibmpc_hardware_chips_ct_vga_extension_read(chip, IBMPC_HARDWARE_CHIPS_CT_VGA_EXTENSION_INDEX_PORT,
            &value) != LIB_STATUS_OK || value != 0u ||
        ibmpc_hardware_chips_ct_vga_extension_write(chip, IBMPC_HARDWARE_CHIPS_CT_VGA_EXTENSION_INDEX_PORT,
            0x80u) != LIB_STATUS_OK || ibmpc_hardware_chips_ct_vga_extension_read(chip,
            IBMPC_HARDWARE_CHIPS_CT_VGA_EXTENSION_INDEX_PORT, &value) != LIB_STATUS_OK ||
        value != 0u || ibmpc_hardware_chips_ct_vga_extension_read(chip,
            IBMPC_HARDWARE_CHIPS_CT_VGA_EXTENSION_DATA_PORT, &value) != LIB_STATUS_OK ||
        value != IBMPC_HARDWARE_CHIPS_CT_VGA_65535_CHIP_VERSION ||
        ibmpc_hardware_chips_ct_vga_extension_write(chip, IBMPC_HARDWARE_CHIPS_CT_VGA_EXTENSION_DATA_PORT,
            0x12u) != LIB_STATUS_OK || ibmpc_hardware_chips_ct_vga_extension_read(chip,
            IBMPC_HARDWARE_CHIPS_CT_VGA_EXTENSION_DATA_PORT, &value) != LIB_STATUS_OK ||
        value != IBMPC_HARDWARE_CHIPS_CT_VGA_65535_CHIP_VERSION ||
        ibmpc_hardware_chips_ct_vga_extension_write(chip, IBMPC_HARDWARE_CHIPS_CT_VGA_EXTENSION_INDEX_PORT,
            0x82u) != LIB_STATUS_OK || ibmpc_hardware_chips_ct_vga_extension_write(chip,
            IBMPC_HARDWARE_CHIPS_CT_VGA_EXTENSION_DATA_PORT, write) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_extension_read(chip, IBMPC_HARDWARE_CHIPS_CT_VGA_EXTENSION_DATA_PORT,
            &value) != LIB_STATUS_OK || value != write ||
        ibmpc_hardware_chips_ct_vga_vram_write(chip, IBMPC_HARDWARE_CHIPS_CT_VGA_VRAM_BYTES - 1u, &write,
            1u) != LIB_STATUS_OK || ibmpc_hardware_chips_ct_vga_vram_read(chip,
            IBMPC_HARDWARE_CHIPS_CT_VGA_VRAM_BYTES - 1u, &value, 1u) != LIB_STATUS_OK ||
        value != write || ibmpc_hardware_chips_ct_vga_vram_read(chip, IBMPC_HARDWARE_CHIPS_CT_VGA_VRAM_BYTES,
            &value, 1u) != LIB_STATUS_INVALID_ARGUMENT;
    ibmpc_hardware_chips_ct_vga_reset(chip);
    snapshot.columns = 42u;
    lib_test_assert(ibmpc_hardware_chips_ct_vga_capture_snapshot(chip, 0u, &snapshot) ==
        LIB_STATUS_UNSUPPORTED && snapshot.columns == 42u);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 0x17u, 0x80u) == LIB_STATUS_OK &&
        ibmpc_hardware_chips_ct_vga_capture_snapshot(chip, 0u, &snapshot) == LIB_STATUS_OK &&
        snapshot.columns == 1u && snapshot.rows == 1u);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 0x17u, 0u) == LIB_STATUS_OK &&
        ibmpc_hardware_chips_ct_vga_capture_snapshot(chip, 0u, &snapshot) == LIB_STATUS_UNSUPPORTED &&
        snapshot.columns == 1u && snapshot.rows == 1u);
    ibmpc_hardware_chips_ct_vga_reset(chip);
    for (lib_u8 map = 0u; map < 4u; ++map) {
        lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03ceu, 0x03cfu, 6u,
            (lib_u8)(map << 2u)) == LIB_STATUS_OK);
        lib_test_assert(ibmpc_hardware_chips_ct_vga_memory_query(chip, bases[map], capacities[map],
            LIB_FALSE) == LIB_STATUS_OK);
        lib_test_assert(ibmpc_hardware_chips_ct_vga_memory_query(chip, bases[map] + 1u,
            capacities[map] - 1u, LIB_TRUE) == LIB_STATUS_OK);
        lib_test_assert(ibmpc_hardware_chips_ct_vga_memory_query(chip, bases[map] + 1u,
            capacities[map], LIB_FALSE) == LIB_STATUS_UNSUPPORTED);
        lib_test_assert(ibmpc_hardware_chips_ct_vga_memory_query(chip, bases[map] - 1u,
            1u, LIB_TRUE) == LIB_STATUS_UNSUPPORTED);
        lib_test_assert(ibmpc_hardware_chips_ct_vga_memory_read(chip, bases[map] + 1u,
            &value, LIB_SIZE_MAX, LIB_FALSE) == LIB_STATUS_UNSUPPORTED && value == write);
        lib_test_assert(ibmpc_hardware_chips_ct_vga_memory_write(chip, bases[map] + 1u,
            &write, LIB_SIZE_MAX) == LIB_STATUS_UNSUPPORTED);
    }
    failed |= ibmpc_hardware_chips_ct_vga_extension_read(chip, IBMPC_HARDWARE_CHIPS_CT_VGA_EXTENSION_INDEX_PORT,
        &value) != LIB_STATUS_OK || value != 0u ||
        ibmpc_hardware_chips_ct_vga_vram_read(chip, IBMPC_HARDWARE_CHIPS_CT_VGA_VRAM_BYTES - 1u, &value,
            1u) != LIB_STATUS_OK || value != 0u;
    failed |= ibmpc_hardware_chips_ct_vga_vga_write(chip, 0x03c0u, 0x05u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_vga_read(chip, 0x03dau, &value) != LIB_STATUS_OK ||
        value != 0x09u ||
        ibmpc_hardware_chips_ct_vga_vga_read(chip, 0x03dau, &value) != LIB_STATUS_OK ||
        value != 0x00u ||
        ibmpc_hardware_chips_ct_vga_vga_write(chip, 0x03c0u, 0x06u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_vga_read(chip, 0x03c1u, &value) != LIB_STATUS_OK ||
        value != 0u;
    failed |= ibmpc_hardware_chips_ct_vga_vga_write(chip, 0x03c4u, 0x05u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_vga_read(chip, 0x03c4u, &value) != LIB_STATUS_OK ||
        value != 0x05u ||
        ibmpc_hardware_chips_ct_vga_vga_read(chip, 0x03c2u, &value) != LIB_STATUS_OK ||
        value != 0u ||
        ibmpc_hardware_chips_ct_vga_vga_write(chip, 0x03c8u, 0x3au) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_vga_read(chip, 0x03c8u, &value) != LIB_STATUS_OK ||
        value != 0x3au ||
        ibmpc_hardware_chips_ct_vga_vga_read(chip, 0x03c7u, &value) != LIB_STATUS_OK || value != 0u ||
        ibmpc_hardware_chips_ct_vga_vga_write(chip, 0x03c7u, 0x3au) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_vga_read(chip, 0x03c7u, &value) != LIB_STATUS_OK || value != 3u ||
        ibmpc_hardware_chips_ct_vga_vga_write(chip, 0x03c8u, 0x3au) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_vga_read(chip, 0x03c7u, &value) != LIB_STATUS_OK || value != 0u ||
        ibmpc_hardware_chips_ct_vga_vga_write(chip, 0x03ceu, 0x08u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_vga_read(chip, 0x03ceu, &value) != LIB_STATUS_OK ||
        value != 0x08u ||
        ibmpc_hardware_chips_ct_vga_vga_write(chip, 0x03c2u, 0x67u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_vga_write(chip, 0x03ccu, 0u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_vga_write(chip, 0x03dau, 0u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_vga_read(chip, 0x03ccu, &value) != LIB_STATUS_OK ||
        value != 0x67u;
    /* Live PC110 observations show ordinary VGA mode 03h uses B8000h,
     * 80 columns, 400 scan lines and 16 raster rows.  This exercises the
     * bounded compatibility model, not a panel mode or VGA graphics engine. */
    failed |= ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03ceu, 0x03cfu, 8u, 0xffu) != LIB_STATUS_OK;
    for (lib_u8 color = 0u; color < 16u; ++color)
        failed |= ibmpc_hardware_test_chips_ct_vga_write_attribute(chip, color, color) != LIB_STATUS_OK ||
            ibmpc_hardware_test_chips_ct_vga_write_color(chip, color, color == 15u ? 63u : 0u,
                color == 15u ? 63u : 0u, color == 15u ? 63u : 0u) != LIB_STATUS_OK;
    failed |= ibmpc_hardware_test_chips_ct_vga_write_attribute(chip, 18u, 15u) != LIB_STATUS_OK;
    failed |= ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03c4u, 0x03c5u, 2u, 4u) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03c4u, 0x03c5u, 4u, 4u) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03ceu, 0x03cfu, 6u, 4u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_memory_write(chip, 0x000a0000u + 0x0820u, &glyph,
            1u) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03c4u, 0x03c5u, 2u, 3u) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03c4u, 0x03c5u, 4u, 2u) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03ceu, 0x03cfu, 6u, 0x0eu) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 1u, 0x4fu) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 7u, 0x1fu) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 9u, 0x0fu) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 10u, 0u) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 11u, 15u) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 0x17u, 0xa3u) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 18u, 0x8fu) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 19u, 40u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_memory_write(chip, 0x000b8000u, "A", 1u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_memory_write(chip, 0x000b8001u, &write, 1u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_capture_snapshot(chip, 0u, &snapshot) != LIB_STATUS_OK ||
        snapshot.kind != IBMPC_HARDWARE_CHIPS_VIDEO_KIND_TEXT || snapshot.columns != 80u ||
        snapshot.rows != 25u || snapshot.text_cell_height != 16u ||
        snapshot.characters[0] != 'A' || snapshot.attributes[0] != write ||
        snapshot.text_glyphs[0x0820u] != glyph ||
        snapshot.buffer_changed != LIB_TRUE ||
        ibmpc_hardware_chips_ct_vga_capture_snapshot(chip, 0u, &snapshot) != LIB_STATUS_OK ||
        snapshot.buffer_changed != LIB_FALSE ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03ceu, 0x03cfu, 6u, 0x0fu) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_capture_snapshot(chip, 0u, &snapshot) != LIB_STATUS_UNSUPPORTED;
    lib_test_assert(failed == 0);
    /* Narrow text modes retain the snapshot's fixed row stride. */
    value = 'B';
    failed |= ibmpc_hardware_chips_ct_vga_vram_write(chip, 40u, &value, 1u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_vram_write(chip, IBMPC_HARDWARE_CHIPS_CT_VGA_VRAM_BYTES / 4u + 40u,
            &write, 1u) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03ceu, 0x03cfu, 6u, 0x0eu) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 1u, 39u) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 19u, 20u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_capture_snapshot(chip, 0u, &snapshot) != LIB_STATUS_OK ||
        snapshot.columns != 40u || snapshot.rows != 25u ||
        snapshot.characters[0] != 'A' || snapshot.characters[40] != 0u ||
        snapshot.characters[IBMPC_HARDWARE_CHIPS_VIDEO_MAX_COLUMNS] != 'B' ||
        snapshot.attributes[IBMPC_HARDWARE_CHIPS_VIDEO_MAX_COLUMNS] != write ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 1u, 79u) != LIB_STATUS_OK;
    lib_test_assert(failed == 0);
    /* Other text address modes retain their existing capture behavior. */
    failed |= ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 1u, 39u) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 19u, 25u) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 0x17u, 0xe3u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_capture_snapshot(chip, 0u, &snapshot) != LIB_STATUS_OK ||
        snapshot.characters[IBMPC_HARDWARE_CHIPS_VIDEO_MAX_COLUMNS] != 'B' ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 0x17u, 0xa3u) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 20u, 0x40u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_capture_snapshot(chip, 0u, &snapshot) != LIB_STATUS_OK ||
        snapshot.characters[IBMPC_HARDWARE_CHIPS_VIDEO_MAX_COLUMNS] != 'B' ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 20u, 0u) != LIB_STATUS_OK;
    lib_test_assert(failed == 0);
    /* Word-addressed text uses CR13/XR0D, not the visible column count. */
    value = 'C';
    failed |= ibmpc_hardware_chips_ct_vga_vram_write(chip, 3u, &value, 1u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_vram_write(chip, 54u, "B", 1u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_vram_write(chip, IBMPC_HARDWARE_CHIPS_CT_VGA_VRAM_BYTES / 4u + 54u,
            &write, 1u) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 1u, 39u) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 13u, 3u) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 15u, 56u) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 19u, 25u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_extension_write(chip, IBMPC_HARDWARE_CHIPS_CT_VGA_EXTENSION_INDEX_PORT, 0x0du) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_extension_write(chip, IBMPC_HARDWARE_CHIPS_CT_VGA_EXTENSION_DATA_PORT, 1u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_capture_snapshot(chip, 0u, &snapshot) != LIB_STATUS_OK ||
        snapshot.characters[0] != 'C' ||
        snapshot.characters[IBMPC_HARDWARE_CHIPS_VIDEO_MAX_COLUMNS] != 'B' ||
        snapshot.attributes[IBMPC_HARDWARE_CHIPS_VIDEO_MAX_COLUMNS] != write ||
        !snapshot.cursor_enabled || snapshot.cursor_x != 2u || snapshot.cursor_y != 1u ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 15u, 45u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_capture_snapshot(chip, 0u, &snapshot) != LIB_STATUS_OK ||
        snapshot.cursor_enabled ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 1u, 79u) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 13u, 0u) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 15u, 0u) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 19u, 40u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_extension_write(chip, IBMPC_HARDWARE_CHIPS_CT_VGA_EXTENSION_DATA_PORT, 0u) != LIB_STATUS_OK;
    lib_test_assert(failed == 0);
    /* Character slots stay 32 bytes even when only 16 rows are displayed. */
    value = 0x42u;
    failed |= ibmpc_hardware_chips_ct_vga_vram_write(chip, 2u * (IBMPC_HARDWARE_CHIPS_CT_VGA_VRAM_BYTES / 4u) +
            2u * IBMPC_HARDWARE_CHIPS_VIDEO_TEXT_GLYPH_BYTES + 0x820u, &value, 1u) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03ceu, 0x03cfu, 6u, 0x0eu) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03c4u, 0x03c5u, 3u, 4u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_capture_snapshot(chip, 0u, &snapshot) != LIB_STATUS_OK ||
        !snapshot.text_font_selection || snapshot.text_foreground_mask != 7u ||
        snapshot.text_glyphs[0x820u] != glyph ||
        snapshot.secondary_text_glyphs[0x820u] != value ||
        snapshot.palette_rgb[15u] != 0xffffffu;
    lib_test_assert(failed == 0);
    /* XR60 defines a half-period of (rate + 1) vertical syncs. */
    failed |= ibmpc_hardware_chips_ct_vga_extension_write(chip, IBMPC_HARDWARE_CHIPS_CT_VGA_EXTENSION_INDEX_PORT,
            0x60u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_extension_read(chip, IBMPC_HARDWARE_CHIPS_CT_VGA_EXTENSION_DATA_PORT,
            &value) != LIB_STATUS_OK || value != 0x83u ||
        ibmpc_hardware_chips_ct_vga_capture_snapshot(chip, 3u, &snapshot) != LIB_STATUS_OK ||
        !snapshot.cursor_enabled || !snapshot.cursor_visible ||
        ibmpc_hardware_chips_ct_vga_capture_snapshot(chip, 4u, &snapshot) != LIB_STATUS_OK ||
        snapshot.cursor_visible || !snapshot.cursor_changed ||
        ibmpc_hardware_chips_ct_vga_capture_snapshot(chip, 4u, &snapshot) != LIB_STATUS_OK ||
        snapshot.cursor_visible || snapshot.cursor_changed ||
        ibmpc_hardware_chips_ct_vga_capture_snapshot(chip, 5u, &snapshot) != LIB_STATUS_OK ||
        snapshot.cursor_visible || snapshot.cursor_changed ||
        ibmpc_hardware_chips_ct_vga_capture_snapshot(chip, 8u, &snapshot) != LIB_STATUS_OK ||
        !snapshot.cursor_visible || !snapshot.cursor_changed ||
        ibmpc_hardware_chips_ct_vga_extension_write(chip, IBMPC_HARDWARE_CHIPS_CT_VGA_EXTENSION_DATA_PORT,
            0x81u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_capture_snapshot(chip, 1u, &snapshot) != LIB_STATUS_OK ||
        !snapshot.cursor_visible ||
        ibmpc_hardware_chips_ct_vga_capture_snapshot(chip, 2u, &snapshot) != LIB_STATUS_OK ||
        snapshot.cursor_visible || !snapshot.cursor_changed ||
        ibmpc_hardware_chips_ct_vga_extension_write(chip, IBMPC_HARDWARE_CHIPS_CT_VGA_EXTENSION_INDEX_PORT,
            0x0eu) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_extension_write(chip, IBMPC_HARDWARE_CHIPS_CT_VGA_EXTENSION_DATA_PORT,
            0x04u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_capture_snapshot(chip, 2u, &snapshot) != LIB_STATUS_OK ||
        !snapshot.cursor_enabled || !snapshot.cursor_visible ||
        ibmpc_hardware_chips_ct_vga_capture_snapshot(chip, 4u, &snapshot) != LIB_STATUS_OK ||
        !snapshot.cursor_visible ||
        ibmpc_hardware_chips_ct_vga_extension_write(chip, IBMPC_HARDWARE_CHIPS_CT_VGA_EXTENSION_DATA_PORT,
            0u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_capture_snapshot(chip, 2u, &snapshot) != LIB_STATUS_OK ||
        snapshot.cursor_visible || !snapshot.cursor_changed ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 10u, 0x20u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_capture_snapshot(chip, 4u, &snapshot) != LIB_STATUS_OK ||
        snapshot.cursor_enabled || snapshot.cursor_visible ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 10u, 0u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_extension_write(chip, IBMPC_HARDWARE_CHIPS_CT_VGA_EXTENSION_INDEX_PORT,
            0x60u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_extension_write(chip, IBMPC_HARDWARE_CHIPS_CT_VGA_EXTENSION_DATA_PORT,
            0x83u) != LIB_STATUS_OK;
    lib_test_assert(failed == 0);
    /* Mode 12h is planar A0000h storage: write a top-left colour through the
     * standard sequencer map mask, then verify copied 640 by 480 scanout. */
    failed |= ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03ceu, 0x03cfu, 6u, 0x05u) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03c4u, 0x03c5u, 4u, 0x04u) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 1u, 79u) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 7u, 0x02u) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 18u, 0xdfu) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 19u, 40u) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03c4u, 0x03c5u, 2u, 1u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_memory_write(chip, 0x000a0000u, &glyph, 1u) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03c4u, 0x03c5u, 2u, 2u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_memory_write(chip, 0x000a0000u, &glyph, 1u) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03c4u, 0x03c5u, 2u, 4u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_memory_write(chip, 0x000a0000u, &glyph, 1u) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03c4u, 0x03c5u, 2u, 8u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_memory_write(chip, 0x000a0000u, &glyph, 1u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_capture_snapshot(chip, 0u, &snapshot) != LIB_STATUS_OK ||
        snapshot.kind != IBMPC_HARDWARE_CHIPS_VIDEO_KIND_VGA_PLANAR16 ||
        snapshot.pixel_width != 640u || snapshot.pixel_height != 480u ||
        snapshot.pixels[0] != 15u || snapshot.pixels[1] != 0u ||
        snapshot.palette_rgb[15u] != 0x00ffffffu ||
        snapshot.buffer_changed != LIB_TRUE ||
        ibmpc_hardware_chips_ct_vga_capture_snapshot(chip, 0u, &snapshot) != LIB_STATUS_OK ||
        snapshot.buffer_changed != LIB_FALSE;
    lib_test_assert(failed == 0);
    failed |= ibmpc_hardware_test_chips_ct_vga_write_attribute(chip, 15u, 0x2au) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_attribute(chip, 20u, 12u) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_color(chip, 0xeau, 63u, 0u, 63u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_capture_snapshot(chip, 0u, &snapshot) != LIB_STATUS_OK ||
        snapshot.palette_rgb[15u] != 0xff00ffu || !snapshot.buffer_changed ||
        ibmpc_hardware_test_chips_ct_vga_write_attribute(chip, 16u, 0x80u) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_attribute(chip, 20u, 13u) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_color(chip, 0xdau, 0u, 63u, 0u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_capture_snapshot(chip, 0u, &snapshot) != LIB_STATUS_OK ||
        snapshot.palette_rgb[15u] != 0x00ff00u ||
        ibmpc_hardware_chips_ct_vga_vga_write(chip, 0x03c6u, 15u) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_color(chip, 10u, 0u, 0u, 63u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_capture_snapshot(chip, 0u, &snapshot) != LIB_STATUS_OK ||
        snapshot.palette_rgb[15u] != 0x0000ffu ||
        ibmpc_hardware_test_chips_ct_vga_write_attribute(chip, 18u, 7u) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_color(chip, 7u, 63u, 63u, 0u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_capture_snapshot(chip, 0u, &snapshot) != LIB_STATUS_OK ||
        snapshot.palette_rgb[15u] != 0xffff00u;
    lib_test_assert(failed == 0);
    /* DAC has one shared address/sequence, including read-index preincrement. */
    failed |= ibmpc_hardware_test_chips_ct_vga_write_attribute(chip, 15u, 63u) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_attribute(chip, 18u, 15u) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_attribute(chip, 16u, 0u) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_attribute(chip, 20u, 12u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_vga_write(chip, 0x03c6u, 0xffu) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_color(chip, 0xffu, 0x7fu, 0x40u, 0x3fu) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_vga_read(chip, 0x03c8u, &value) != LIB_STATUS_OK || value != 0u ||
        ibmpc_hardware_chips_ct_vga_capture_snapshot(chip, 0u, &snapshot) != LIB_STATUS_OK ||
        snapshot.palette_rgb[15u] != 0xff00ffu ||
        ibmpc_hardware_chips_ct_vga_vga_write(chip, 0x03c7u, 0xffu) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_vga_read(chip, 0x03c8u, &value) != LIB_STATUS_OK || value != 0u ||
        ibmpc_hardware_chips_ct_vga_vga_read(chip, 0x03c9u, &value) != LIB_STATUS_OK || value != 0x7fu ||
        ibmpc_hardware_chips_ct_vga_vga_write(chip, 0x03c9u, 0x3fu) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_vga_read(chip, 0x03c9u, &value) != LIB_STATUS_OK || value != 0x3fu ||
        ibmpc_hardware_chips_ct_vga_vga_read(chip, 0x03c8u, &value) != LIB_STATUS_OK || value != 1u;
    lib_test_assert(failed == 0);
    /* The PC110 guest can use a wider planar pitch and fewer visible lines. */
    for (lib_u8 plane = 0u; plane < 4u; ++plane) {
        const lib_u8 row_pixel = plane == 1u ? 0x80u : 0u;
        failed |= ibmpc_hardware_chips_ct_vga_vram_write(chip,
            plane * (IBMPC_HARDWARE_CHIPS_CT_VGA_VRAM_BYTES / 4u) + 128u, &row_pixel, 1u) != LIB_STATUS_OK;
    }
    failed |= ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 7u, 0x3eu) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 18u, 0xdau) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 19u, 0x40u) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03c4u, 0x03c5u, 4u, 0x06u) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03ceu, 0x03cfu, 5u, 0x02u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_capture_snapshot(chip, 0u, &snapshot) != LIB_STATUS_OK ||
        snapshot.kind != IBMPC_HARDWARE_CHIPS_VIDEO_KIND_VGA_PLANAR16 ||
        snapshot.pixel_width != 640u || snapshot.pixel_height != 475u ||
        snapshot.pixels[640u] != 2u || snapshot.pixels[641u] != 0u ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 19u, 39u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_capture_snapshot(chip, 0u, &snapshot) != LIB_STATUS_UNSUPPORTED ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 19u, 0x40u) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03c4u, 0x03c5u, 4u, 0x0eu) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_capture_snapshot(chip, 0u, &snapshot) != LIB_STATUS_UNSUPPORTED ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03c4u, 0x03c5u, 4u, 0x06u) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 1u, 90u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_capture_snapshot(chip, 0u, &snapshot) != LIB_STATUS_UNSUPPORTED ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 1u, 79u) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 12u, 0xffu) != LIB_STATUS_OK ||
        ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 13u, 0xffu) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_ct_vga_capture_snapshot(chip, 0u, &snapshot) != LIB_STATUS_UNSUPPORTED;
    lib_test_assert(failed == 0);
    /* Distinct plane bits, a nonzero start and padded rows exercise scanout. */
    for (lib_u8 plane = 0u; plane < 4u; ++plane) {
        for (lib_u32 offset = 0u; offset < 24u; ++offset) {
            const lib_u8 pattern = (lib_u8)(0x96u + plane * 37u + offset * 19u);
            lib_test_assert(ibmpc_hardware_chips_ct_vga_vram_write(chip,
                plane * (IBMPC_HARDWARE_CHIPS_CT_VGA_VRAM_BYTES / 4u) + offset,
                &pattern, 1u) == LIB_STATUS_OK);
        }
    }
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 1u, 2u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 7u, 0u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 18u, 2u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 19u, 3u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 12u, 0u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_test_chips_ct_vga_write_indexed(chip, 0x03d4u, 0x03d5u, 13u, 2u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_chips_ct_vga_capture_snapshot(chip, 0u, &snapshot) == LIB_STATUS_OK);
    lib_test_assert(snapshot.pixel_width == 24u && snapshot.pixel_height == 3u);
    for (lib_u32 pixel = 0u; pixel < 72u; ++pixel) {
        const lib_u32 offset = 4u + (pixel / 24u) * 6u + (pixel % 24u) / 8u;
        lib_u8 expected = 0u;
        for (lib_u8 plane = 0u; plane < 4u; ++plane) {
            const lib_u8 pattern = (lib_u8)(0x96u + plane * 37u + offset * 19u);
            if ((pattern & (0x80u >> (pixel & 7u))) != 0u)
                expected |= (lib_u8)(1u << plane);
        }
        lib_test_assert(snapshot.pixels[pixel] == expected);
    }
    ibmpc_hardware_test_chips_ct_vga_verify_planar(chip);
    ibmpc_hardware_chips_ct_vga_destroy(chip);
    ibmpc_hardware_test_chips_ct_vga_verify_65510_banks();
    ibmpc_hardware_test_chips_ct_vga_verify_65510_panel(&snapshot);
    ibmpc_hardware_test_chips_ct_vga_verify_65510_packed_scanout(&snapshot);
    return failed;
}
