#include "addon/common/vbe.h"
#include <assert.h>

int app_runos_test_addon_common_check_modes(void);

int app_runos_test_addon_common_check_modes(void)
{
    /* A padded VBE 3 linear surface. Its banked pitch and masks differ. */
    lib_u8 info[256] = {
        [0] = 0xdb, [18] = 0x20, [19] = 3, [20] = 0x58, [21] = 2,
        [24] = 1, [25] = 32, [27] = 6, [43] = 0xe0, [51] = 16,
        [54] = 8, [55] = 16, [56] = 8, [57] = 8, [58] = 8
    };
    app_runos_addon_common_mode mode;
    const lib_u32 size = 4096u * 600;
    assert(app_runos_addon_common_describe(&mode, 0x147, info, 0x300, size));
    assert(mode.pitch == 4096 && mode.number == 0x147 && mode.base == 0xe0000000);
    assert(mode.width == 800 && mode.height == 600);
    assert(!app_runos_addon_common_describe(&mode, 0x147, info, 0x300, size - 1));
    info[16] = 128;
    info[17] = 12;
    for (int i = 0; i < 6; ++i) info[31 + i] = info[54 + i];
    assert(app_runos_addon_common_describe(&mode, 0x149, info, 0x200, size));
    assert(mode.pitch == 3200);
    info[0] &= 0x7f;
    assert(!app_runos_addon_common_describe(&mode, 0x149, info, 0x200, size));
    /* Preserve standard and custom dimensions independently of mode order. */
    const lib_u32 sizes[] = {
        640u | (480u << 16), 800u | (600u << 16), 1024u | (768u << 16),
        1280u | (1024u << 16), 1920u | (1080u << 16), 1280u | (649u << 16),
        1101u | (571u << 16), 1900u | (1080u << 16), 1920u | (900u << 16)
    };
    for (lib_size i = 0; i < sizeof(sizes) / sizeof(sizes[0]); ++i)
        assert(app_runos_addon_common_size(sizes[i]) == sizes[i]);
    assert(app_runos_addon_common_size(639u | (479u << 16)) == sizes[0]);
    assert(app_runos_addon_common_size(700u) == (700u | (480u << 16)));
    assert(app_runos_addon_common_size(620u << 16) == (640u | (620u << 16)));
    return 0;
}
