#include "lib/types/test_interface.h"
#include "ibmpc-hardware/chips/svga/svga_interface.h"

static lib_u32 ibmpc_hardware_test_chips_svga_pixels[17u * 1024u * 1024u / 4u + 1u];
static const lib_u32 ibmpc_hardware_test_chips_svga_colors[256];

static void ibmpc_hardware_test_chips_svga_check_mode(ibmpc_hardware_chips_svga_device *chip, lib_u32 depth)
{
    const lib_u32 mode = (depth << 24) | (480u << 12) | 640u;
    ibmpc_hardware_chips_svga_raster view;
    ibmpc_hardware_test_chips_svga_pixels[0] = 1;
    ibmpc_hardware_chips_svga_write(chip, 0, 4, mode);
    lib_test_assert(ibmpc_hardware_test_chips_svga_pixels[0] == 1 && ibmpc_hardware_chips_svga_read(chip, 0) == mode);
    ibmpc_hardware_chips_svga_write(chip, 0, 4, mode | 0x80000000u);
    lib_test_assert(!ibmpc_hardware_test_chips_svga_pixels[0]);
    ibmpc_hardware_chips_svga_write(chip, 0, 4, 1);
    ibmpc_hardware_chips_svga_write(chip, 4, 4, 639);
    lib_test_assert(ibmpc_hardware_chips_svga_read(chip, 4) == 640);
    ibmpc_hardware_chips_svga_write(chip, 4, 4, 800);
    ibmpc_hardware_chips_svga_write(chip, 8, 4, 161);
    lib_test_assert(!ibmpc_hardware_chips_svga_read(chip, 8));
    ibmpc_hardware_chips_svga_write(chip, 8, 4, 804);
    lib_test_assert(ibmpc_hardware_chips_svga_view(chip, ibmpc_hardware_test_chips_svga_colors, &view));
    lib_test_assert(view.width == 640 && view.height == 480 && view.format == depth);
    lib_test_assert(view.stride == 800 && view.palette == (depth == 8 ? ibmpc_hardware_test_chips_svga_colors : LIB_NULL));
    lib_test_assert(view.pixels == ibmpc_hardware_test_chips_svga_pixels + 804 * depth / 32);
    for (unsigned i = 0; i < 4; ++i) {
        ibmpc_hardware_chips_svga_write(chip, i, i ? 4 : 2, 0);
        lib_test_assert(ibmpc_hardware_chips_svga_read(chip, i) == mode >> (8 * i));
        ibmpc_hardware_chips_svga_extended_write(chip, 4 + i, i ? 4 : 1, 12000000);
        lib_test_assert(ibmpc_hardware_chips_svga_extended_read(chip, 4 + i) == IBMPC_HARDWARE_CHIPS_SVGA_FRAME_NS >> (8 * i));
    }
}

static void ibmpc_hardware_test_chips_svga_check_capacity(void)
{
    ibmpc_hardware_chips_svga_device chip = {
        .bytes = sizeof(ibmpc_hardware_test_chips_svga_pixels) - sizeof(lib_u32),
        .pixels = ibmpc_hardware_test_chips_svga_pixels
    };
    const lib_u32 end = chip.bytes / sizeof(lib_u32);
    const lib_u32 mode = (32u << 24) | (768u << 12) | 1024u;
    const lib_u32 last = end - 768u * 1024u;
    chip.pixels[end - 1] = chip.pixels[end] = 1;
    ibmpc_hardware_chips_svga_write(&chip, 0, 4, mode | 0x80000000u);
    lib_test_assert(chip.pixels[end - 1] == 0 && chip.pixels[end] == 1);
    ibmpc_hardware_chips_svga_extended_write(&chip, 0, 4, 272);
    ibmpc_hardware_chips_svga_extended_write(&chip, 0, 4, 273);
    lib_test_assert(ibmpc_hardware_chips_svga_window(&chip) == (lib_u8 *)chip.pixels + chip.bytes - 65536u);
    ibmpc_hardware_chips_svga_extended_write(&chip, 8, 4, last);
    ibmpc_hardware_chips_svga_extended_write(&chip, 8, 4, last + 1024u);
    ibmpc_hardware_chips_svga_retrace(&chip);
    lib_test_assert(ibmpc_hardware_chips_svga_read(&chip, 8) == last);
    ibmpc_hardware_chips_svga_extended_write(&chip, 16, 4, mode);
    ibmpc_hardware_chips_svga_extended_write(&chip, 20, 4, 1024);
    ibmpc_hardware_chips_svga_extended_write(&chip, 24, 4, last);
    lib_test_assert(ibmpc_hardware_chips_svga_extended_read(&chip, 28));
    ibmpc_hardware_chips_svga_extended_write(&chip, 24, 4, last + 1024u);
    lib_test_assert(!ibmpc_hardware_chips_svga_extended_read(&chip, 28));
    lib_test_assert(ibmpc_hardware_chips_svga_extended_read(&chip, 16) == chip.bytes);
    ibmpc_hardware_chips_svga_reset(&chip);
    lib_test_assert(ibmpc_hardware_chips_svga_extended_read(&chip, 18) == 272);
}

lib_i32 main(void)
{
    ibmpc_hardware_chips_svga_device chip = {
        .bytes = IBMPC_HARDWARE_CHIPS_SVGA_MIN_BYTES, .pixels = ibmpc_hardware_test_chips_svga_pixels
    };
    ibmpc_hardware_chips_svga_reset(&chip);
    for (unsigned depth = 8; depth <= 32; depth *= 2) ibmpc_hardware_test_chips_svga_check_mode(&chip, depth);
    ibmpc_hardware_chips_svga_extended_write(&chip, 0, 4, 256);
    ibmpc_hardware_chips_svga_extended_write(&chip, 0, 4, 257);
    lib_test_assert(ibmpc_hardware_chips_svga_window(&chip) == (lib_u8 *)ibmpc_hardware_test_chips_svga_pixels + 255 * 65536);
    ibmpc_hardware_chips_svga_extended_write(&chip, 4, 4, 10000000);
    ibmpc_hardware_chips_svga_extended_write(&chip, 4, 4, 40000001);
    lib_test_assert(ibmpc_hardware_chips_svga_extended_read(&chip, 4) == 10000000);
    ibmpc_hardware_chips_svga_extended_write(&chip, 8, 4, 0);
    lib_test_assert(ibmpc_hardware_chips_svga_extended_read(&chip, 8) == 1);
    ibmpc_hardware_chips_svga_retrace(&chip);
    lib_test_assert(!ibmpc_hardware_chips_svga_read(&chip, 8) && !ibmpc_hardware_chips_svga_extended_read(&chip, 8));
    ibmpc_hardware_chips_svga_extended_write(&chip, 8, 4, 800);
    ibmpc_hardware_chips_svga_write(&chip, 8, 4, 4);
    ibmpc_hardware_chips_svga_retrace(&chip);
    lib_test_assert(ibmpc_hardware_chips_svga_read(&chip, 8) == 4);
    for (unsigned i = 0; i <= 8; i += 4)
        ibmpc_hardware_chips_svga_extended_write(&chip, 16 + i, 4, ibmpc_hardware_chips_svga_read(&chip, i));
    lib_test_assert(ibmpc_hardware_chips_svga_extended_read(&chip, 28));
    ibmpc_hardware_chips_svga_extended_write(&chip, 24, 4, LIB_UINT32_MAX);
    lib_test_assert(!ibmpc_hardware_chips_svga_extended_read(&chip, 28));
    ibmpc_hardware_chips_svga_extended_write(&chip, 8, 4, 800);
    ibmpc_hardware_chips_svga_reset(&chip);
    lib_test_assert(!ibmpc_hardware_chips_svga_window(&chip) && !ibmpc_hardware_chips_svga_extended_read(&chip, 8));
    lib_test_assert(ibmpc_hardware_chips_svga_extended_read(&chip, 12) == 2 && ibmpc_hardware_chips_svga_extended_read(&chip, 28));
    ibmpc_hardware_test_chips_svga_check_capacity();
    return 0;
}
