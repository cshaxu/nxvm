#include "addon/common/vbe.h"
#include <assert.h>

int runvid_check_modes(void);

int runvid_check_modes(void)
{
    /* A padded VBE 3 linear surface. Its banked pitch and masks differ. */
    uint8_t info[256] = {
        [0] = 0xdb, [18] = 0x20, [19] = 3, [20] = 0x58, [21] = 2,
        [24] = 1, [25] = 32, [27] = 6, [43] = 0xe0, [51] = 16,
        [54] = 8, [55] = 16, [56] = 8, [57] = 8, [58] = 8
    };
    runvid_mode mode;
    const uint32_t size = 4096u * 600;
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
    return 0;
}
