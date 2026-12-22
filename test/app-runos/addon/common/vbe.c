#include "addon/common/vbe.h"
#include <assert.h>

int runvid_check_modes(void);

int runvid_check_modes(void)
{
    /* A padded VBE 3 linear surface. Its banked pitch and masks differ. */
    lib_u8 info[256] = {
        [0] = 0xdb, [18] = 0x20, [19] = 3, [20] = 0x58, [21] = 2,
        [24] = 1, [25] = 32, [27] = 6, [43] = 0xe0, [51] = 16,
        [54] = 8, [55] = 16, [56] = 8, [57] = 8, [58] = 8
    };
    runvid_mode mode;
    const lib_u32 size = 4096u * 600;
    assert(runvid_describe(&mode, 0x147, info, 0x300, size));
    assert(mode.pitch == 4096 && mode.number == 0x147 && mode.base == 0xe0000000);
    assert(mode.width == 800 && mode.height == 600);
    assert(!runvid_describe(&mode, 0x147, info, 0x300, size - 1));
    info[16] = 128;
    info[17] = 12;
    for (int i = 0; i < 6; ++i) info[31 + i] = info[54 + i];
    assert(runvid_describe(&mode, 0x149, info, 0x200, size));
    assert(mode.pitch == 3200);
    info[0] &= 0x7f;
    assert(!runvid_describe(&mode, 0x149, info, 0x200, size));
    /* Windows can put the preferred mode first. */
    const runvid_mode modes[] = {
        {.width = 1024, .height = 768}, {.width = 1920, .height = 1080},
        {.width = 640, .height = 480}, {.width = 1280, .height = 1024},
        {.width = 800, .height = 600}
    };
    for (lib_u32 i = 0; i < 5; ++i)
        assert(runvid_fit(modes, 5, modes[i].width, modes[i].height) == i);
    assert(runvid_fit(modes, 5, 1900, 1080) == 3);
    assert(runvid_fit(modes, 5, 1920, 900) == 0);
    assert(runvid_fit(modes, 5, 639, 479) == 2);
    assert(runvid_fit(modes, 4, 800, 600) == 2);
    return 0;
}
