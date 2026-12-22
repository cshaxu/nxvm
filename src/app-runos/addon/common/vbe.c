#include "vbe.h"

lib_u16 runvid_word(const lib_u8 *bytes)
{
    return (lib_u16)(bytes[0] | (bytes[1] << 8));
}

lib_u32 runvid_dword(const lib_u8 *bytes)
{
    return runvid_word(bytes) | ((lib_u32)runvid_word(bytes + 2) << 16);
}

/* Direct-color XRGB8888 only. VBE 3 has separate linear layout fields. */
int runvid_describe(runvid_mode *mode, lib_u16 number, const lib_u8 *info,
    lib_u16 version, lib_u32 capacity)
{
    const lib_u8 *mask = info + (version >= 0x300 ? 54 : 31);
    const lib_u16 width = runvid_word(info + 18);
    const lib_u16 height = runvid_word(info + 20);
    const lib_u16 pitch = runvid_word(info + (version >= 0x300 ? 50 : 16));
    const lib_u32 base = runvid_dword(info + 40);
    if ((info[0] & 0x99) != 0x99 || info[24] != 1 || info[25] != 32 || info[27] != 6 ||
        runvid_dword(mask) != 0x08081008 || runvid_word(mask + 4) != 8 ||
        !width || !height || pitch < width * 4u || pitch % 4 ||
        !base || (lib_u32)pitch * height > capacity) return 0;
    *mode = (runvid_mode){number, width, height, pitch, base};
    return 1;
}

lib_u32 runvid_fit(const runvid_mode *modes, lib_u32 count, lib_u32 width, lib_u32 height)
{
    lib_u32 best = count, smallest = count;
    lib_u32 largest_area = 0, smallest_area = 0xffffffffu;
    for (lib_u32 i = 0; i < count; ++i) {
        const runvid_mode *mode = &modes[i];
        const lib_u32 area = (lib_u32)mode->width * mode->height;
        if (area < smallest_area) {
            smallest = i;
            smallest_area = area;
        }
        if (mode->width <= width && mode->height <= height && area > largest_area) {
            best = i;
            largest_area = area;
        }
    }
    return best == count ? smallest : best;
}
