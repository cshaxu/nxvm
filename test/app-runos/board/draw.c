#include "board/display_interface.h"
#include "lib/types/test_interface.h"

static lib_u32 surface[8 * 3];
static runos_rage device = {.pixels = surface};

static void write_register(lib_u32 offset, lib_u32 value)
{
    device.words[offset / 4] = value;
    runos_rage_draw(&device, offset);
}

int main(void)
{
    write_register(0x500, 1u << 22);
    write_register(0x580, 1u << 22);
    write_register(0x6a8, 6u << 16 | 1u);
    write_register(0x6b4, 2u << 16);
    write_register(0x6c8, LIB_UINT32_MAX);
    write_register(0x6fc, 0x00102870u);
    write_register(0x6c4, 0x123456u);
    write_register(0x518, 8u << 16 | 3u);
    for (unsigned i = 0; i < 24; ++i)
        lib_test_assert(surface[i] == (i % 8 == 0 || i % 8 == 7 ? 0u : 0x123456u));

    write_register(0x6fc, 0x00d02850u);
    write_register(0x6d0, 6u); /* Mono source, 32-bit destination. */
    write_register(0x6c4, 0xff0000u);
    write_register(0x518, 8u << 16 | 2u);
    write_register(0x600, 0x2040u);
    lib_test_assert(surface[1] == 0xff0000u && surface[2] == 0x123456u);
    lib_test_assert(surface[9] == 0x123456u && surface[10] == 0xff0000u);

    write_register(0x6fc, 0x00a02870u);
    write_register(0x58c, 4u << 16);
    write_register(0x50c, 5u << 16);
    write_register(0x518, 4u << 16 | 1u);
    lib_test_assert(surface[2] == 0xff0000u && surface[3] == 0x123456u);
    write_register(0x6a8, 7u << 16);
    write_register(0x50c, 0u);
    write_register(0x6fc, 0x00102860u);
    write_register(0x518, 8u << 16 | 2u);
    for (unsigned i = 0; i < 8; ++i) lib_test_assert(surface[i] == 0u);
    for (unsigned i = 0; i < 8; ++i) surface[i] = i;
    write_register(0x6fc, 0x00a02870u);
    write_register(0x58c, 6u << 16);
    write_register(0x50c, 7u << 16);
    write_register(0x518, 7u << 16 | 1u);
    for (unsigned i = 1; i < 8; ++i) lib_test_assert(surface[i] == i - 1u);
    return 0;
}
