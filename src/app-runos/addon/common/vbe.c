#include "vbe.h"

lib_u16 app_runos_addon_common_word(const lib_u8 *bytes)
{
    return (lib_u16)(bytes[0] | (bytes[1] << 8));
}

lib_u32 app_runos_addon_common_dword(const lib_u8 *bytes)
{
    return app_runos_addon_common_word(bytes) | ((lib_u32)app_runos_addon_common_word(bytes + 2) << 16);
}

/* Direct-color XRGB8888 only. VBE 3 has separate linear layout fields. */
int app_runos_addon_common_describe(app_runos_addon_common_mode *mode, lib_u16 number, const lib_u8 *info,
    lib_u16 version, lib_u32 capacity)
{
    const lib_u8 *mask = info + (version >= 0x300 ? 54 : 31);
    const lib_u16 width = app_runos_addon_common_word(info + 18);
    const lib_u16 height = app_runos_addon_common_word(info + 20);
    const lib_u16 pitch = app_runos_addon_common_word(info + (version >= 0x300 ? 50 : 16));
    const lib_u32 base = app_runos_addon_common_dword(info + 40);
    if ((info[0] & 0x99) != 0x99 || info[24] != 1 || info[25] != 32 || info[27] != 6 ||
        app_runos_addon_common_dword(mask) != 0x08081008 || app_runos_addon_common_word(mask + 4) != 8 ||
        !width || !height || pitch < width * 4u || pitch % 4 ||
        !base || (lib_u32)pitch * height > capacity) return 0;
    *mode = (app_runos_addon_common_mode){number, width, height, pitch, base};
    return 1;
}

/* The host caps the viewport at the scanout limit. Windows still
 * needs a desktop at least as large as the smallest VGA mode. */
lib_u32 app_runos_addon_common_size(lib_u32 viewport)
{
    const lib_u32 x = viewport & 65535u, y = viewport >> 16;
    return (x < 640u ? 640u : x) | ((y < 480u ? 480u : y) << 16);
}
