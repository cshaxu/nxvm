#include "vbe.h"

uint16_t runvid_word(const uint8_t *bytes)
{
    return (uint16_t)(bytes[0] | (bytes[1] << 8));
}

uint32_t runvid_dword(const uint8_t *bytes)
{
    return runvid_word(bytes) | ((uint32_t)runvid_word(bytes + 2) << 16);
}

/* Direct-color XRGB8888 only. VBE 3 has separate linear layout fields. */
int runvid_describe(runvid_mode *mode, uint16_t number, const uint8_t *info,
    uint16_t version, uint32_t capacity)
{
    const uint8_t *mask = info + (version >= 0x300 ? 54 : 31);
    const uint16_t width = runvid_word(info + 18);
    const uint16_t height = runvid_word(info + 20);
    const uint16_t pitch = runvid_word(info + (version >= 0x300 ? 50 : 16));
    const uint32_t base = runvid_dword(info + 40);
    if ((info[0] & 0x99) != 0x99 || info[24] != 1 || info[25] != 32 || info[27] != 6 ||
        runvid_dword(mask) != 0x08081008 || runvid_word(mask + 4) != 8 ||
        !width || !height || pitch < width * 4u || pitch % 4 ||
        !base || (uint32_t)pitch * height > capacity) return 0;
    *mode = (runvid_mode){number, width, height, pitch, base};
    return 1;
}
