#include "lib/types/test_interface.h"
#include "nxvm-hardware/chips/svga/svga_interface.h"

static lib_u32 nxvm_hardware_test_chips_svga_pixels[NXVM_HARDWARE_CHIPS_SVGA_BYTES / 4];
static const lib_u32 nxvm_hardware_test_chips_svga_colors[256];

static void nxvm_hardware_test_chips_svga_check_mode(nxvm_hardware_chips_svga_device *chip, lib_u32 depth)
{
    const lib_u32 mode = (depth << 24) | (480u << 12) | 640u;
    nxvm_hardware_chips_svga_raster view;
    nxvm_hardware_test_chips_svga_pixels[0] = 1;
    nxvm_hardware_chips_svga_write(chip, 0, 4, mode);
    lib_test_assert(nxvm_hardware_test_chips_svga_pixels[0] == 1 && nxvm_hardware_chips_svga_read(chip, 0) == mode);
    nxvm_hardware_chips_svga_write(chip, 0, 4, mode | 0x80000000u);
    lib_test_assert(!nxvm_hardware_test_chips_svga_pixels[0]);
    nxvm_hardware_chips_svga_write(chip, 0, 4, 1);
    nxvm_hardware_chips_svga_write(chip, 4, 4, 639);
    lib_test_assert(nxvm_hardware_chips_svga_read(chip, 4) == 640);
    nxvm_hardware_chips_svga_write(chip, 4, 4, 800);
    nxvm_hardware_chips_svga_write(chip, 8, 4, 161);
    lib_test_assert(!nxvm_hardware_chips_svga_read(chip, 8));
    nxvm_hardware_chips_svga_write(chip, 8, 4, 804);
    lib_test_assert(nxvm_hardware_chips_svga_view(chip, nxvm_hardware_test_chips_svga_colors, &view));
    lib_test_assert(view.width == 640 && view.height == 480 && view.format == depth);
    lib_test_assert(view.stride == 800 && view.palette == (depth == 8 ? nxvm_hardware_test_chips_svga_colors : LIB_NULL));
    lib_test_assert(view.pixels == nxvm_hardware_test_chips_svga_pixels + 804 * depth / 32);
    for (unsigned i = 0; i < 4; ++i) {
        nxvm_hardware_chips_svga_write(chip, i, i ? 4 : 2, 0);
        lib_test_assert(nxvm_hardware_chips_svga_read(chip, i) == mode >> (8 * i));
        nxvm_hardware_chips_svga_extended_write(chip, 4 + i, i ? 4 : 1, 12000000);
        lib_test_assert(nxvm_hardware_chips_svga_extended_read(chip, 4 + i) == NXVM_HARDWARE_CHIPS_SVGA_FRAME_NS >> (8 * i));
    }
}

lib_i32 main(void)
{
    nxvm_hardware_chips_svga_device chip = {.pixels = nxvm_hardware_test_chips_svga_pixels};
    nxvm_hardware_chips_svga_reset(&chip);
    for (unsigned depth = 8; depth <= 32; depth *= 2) nxvm_hardware_test_chips_svga_check_mode(&chip, depth);
    nxvm_hardware_chips_svga_extended_write(&chip, 0, 4, 256);
    nxvm_hardware_chips_svga_extended_write(&chip, 0, 4, 257);
    lib_test_assert(nxvm_hardware_chips_svga_window(&chip) == (lib_u8 *)nxvm_hardware_test_chips_svga_pixels + 255 * 65536);
    nxvm_hardware_chips_svga_extended_write(&chip, 4, 4, 10000000);
    nxvm_hardware_chips_svga_extended_write(&chip, 4, 4, 40000001);
    lib_test_assert(nxvm_hardware_chips_svga_extended_read(&chip, 4) == 10000000);
    nxvm_hardware_chips_svga_extended_write(&chip, 8, 4, 0);
    lib_test_assert(nxvm_hardware_chips_svga_extended_read(&chip, 8) == 1);
    nxvm_hardware_chips_svga_retrace(&chip);
    lib_test_assert(!nxvm_hardware_chips_svga_read(&chip, 8) && !nxvm_hardware_chips_svga_extended_read(&chip, 8));
    nxvm_hardware_chips_svga_extended_write(&chip, 8, 4, 800);
    nxvm_hardware_chips_svga_write(&chip, 8, 4, 4);
    nxvm_hardware_chips_svga_retrace(&chip);
    lib_test_assert(nxvm_hardware_chips_svga_read(&chip, 8) == 4);
    for (unsigned i = 0; i <= 8; i += 4)
        nxvm_hardware_chips_svga_extended_write(&chip, 16 + i, 4, nxvm_hardware_chips_svga_read(&chip, i));
    lib_test_assert(nxvm_hardware_chips_svga_extended_read(&chip, 28));
    nxvm_hardware_chips_svga_extended_write(&chip, 24, 4, LIB_UINT32_MAX);
    lib_test_assert(!nxvm_hardware_chips_svga_extended_read(&chip, 28));
    nxvm_hardware_chips_svga_extended_write(&chip, 8, 4, 800);
    nxvm_hardware_chips_svga_reset(&chip);
    lib_test_assert(!nxvm_hardware_chips_svga_window(&chip) && !nxvm_hardware_chips_svga_extended_read(&chip, 8));
    lib_test_assert(nxvm_hardware_chips_svga_extended_read(&chip, 12) == 2 && nxvm_hardware_chips_svga_extended_read(&chip, 28));
    return 0;
}
