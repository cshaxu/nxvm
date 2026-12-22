#include "display_interface.h"

/* Block 0 byte offsets from the register BAR. */
enum {
    DST = 0x500, XY = 0x50c, SIZE = 0x518, SRC = 0x580, SOURCE_XY = 0x58c,
    PATTERN = 0x680, LEFT_RIGHT = 0x6a8, TOP_BOTTOM = 0x6b4,
    BACKGROUND = 0x6c0, FOREGROUND = 0x6c4, MASK = 0x6c8, FORMAT = 0x6d0,
    MIX = 0x6d4, SELECT = 0x6d8, SETUP = 0x6fc, TRAJECTORY = 0x730
};

static lib_u32 combine(lib_u32 op, lib_u32 src, lib_u32 dst)
{
    switch (op & 15u) {
    case 0: return ~dst;
    case 1: return 0;
    case 2: return LIB_UINT32_MAX;
    case 3: return dst;
    case 4: return ~src;
    case 5: return dst ^ src;
    case 6: return ~(dst ^ src);
    case 7: return src;
    case 8: return ~(dst & src);
    case 9: return dst | ~src;
    case 10: return src | ~dst;
    case 11: return dst | src;
    case 12: return dst & src;
    case 13: return ~dst & src;
    case 14: return dst & ~src;
    default: return ~(dst | src);
    }
}

static void setup(runos_rage *chip, lib_u32 value)
{
    const lib_u32 op = (value >> 20) & 15u;
    const lib_u32 format = (value >> 3) & 7u;
    const lib_bool copy = op >= 8u && op <= 11u;
    const lib_bool mono = op == 3u || op == 12u || op == 13u;
    lib_u32 *r = chip->words;
    r[FORMAT / 4] = format | ((value & 64u) ? format << 8 : 0u);
    r[TRAJECTORY / 4] = copy ? op & 3u : 3u;
    r[MIX / 4] = op == 1u || op == 12u || op == 13u ? 0x70003u : 0x70007u;
    if (copy) r[SELECT / 4] = 0x300u;
    else if (mono) r[SELECT / 4] = 0x20100u;
    else if (op == 5u) r[SELECT / 4] = 0x10100u;
    else r[SELECT / 4] = op == 2u ? 0x200u : 0x100u;
}

static lib_u8 *address(runos_rage *chip, lib_u32 surface, lib_u32 x, lib_u32 y, lib_u32 bytes)
{
    const lib_u32 pitch = (surface >> 22) * 8u;
    if (x >= pitch || y > 8191u) return LIB_NULL;
    const lib_u32 offset = (surface & 0xfffffu) * 8u + (y * pitch + x) * bytes;
    if (offset > RUNOS_DISPLAY_BYTES - bytes) return LIB_NULL;
    return (lib_u8 *)chip->pixels + offset;
}

static lib_bool clipped(lib_u32 limits, lib_u32 position)
{
    return position < (limits & 0xffffu) || position > (limits >> 16);
}

static void draw_pixel(runos_rage *chip, lib_bool ink, lib_u32 host)
{
    const lib_u32 *r = chip->words;
    const lib_u32 dx = (r[TRAJECTORY / 4] & 1u) ? chip->column : 0u - chip->column;
    const lib_u32 dy = (r[TRAJECTORY / 4] & 2u) ? chip->row : 0u - chip->row;
    const lib_u32 x = (r[XY / 4] >> 16) + dx;
    const lib_u32 y = (r[XY / 4] & 0xffffu) + dy;
    if (clipped(r[LEFT_RIGHT / 4], x) || clipped(r[TOP_BOTTOM / 4], y)) return;

    const lib_u32 format = r[FORMAT / 4] & 7u;
    const lib_u32 bytes = format == 6u ? 4u : format == 2u ? 1u : 2u;
    lib_u8 *destination = address(chip, r[DST / 4], x, y, bytes);
    if (!destination) return;
    if ((r[SELECT / 4] >> 16) == 1u) {
        const lib_u32 bits = r[PATTERN / 4 + ((y >> 2) & 1u)];
        ink = (bits >> ((y & 3u) * 8u + (x & 7u))) & 1u;
    }

    const lib_u32 selector = (r[SELECT / 4] >> (ink ? 8 : 0)) & 7u;
    lib_u32 src = 0, dst = 0;
    if (selector == 3u) {
        const lib_u32 xy = r[SOURCE_XY / 4];
        const lib_u8 *origin = address(chip, r[SRC / 4],
            (xy >> 16) + dx, (xy & 0xffffu) + dy, bytes);
        if (!origin) return;
        lib_memory_copy(&src, origin, bytes);
    } else if (selector == 2u) src = host;
    else src = r[selector ? FOREGROUND / 4 : BACKGROUND / 4];

    lib_memory_copy(&dst, destination, bytes);
    const lib_u32 result = combine(r[MIX / 4] >> (ink ? 16 : 0), src, dst);
    const lib_u32 output = dst ^ ((result ^ dst) & r[MASK / 4]);
    lib_memory_copy(destination, &output, bytes);
}

/* Whole unclipped rows only. A copy that intentionally propagates
 * overwritten pixels must retain the programmed traversal order. */
static lib_bool rectangle(runos_rage *chip, lib_u32 width, lib_u32 height, lib_u32 format)
{
    const lib_u32 *r = chip->words;
    const lib_u32 select = r[SELECT / 4];
    const lib_u32 bytes = format == 6u ? 4u : 2u;
    const lib_u32 mask = bytes == 4u ? LIB_UINT32_MAX : 0xffffu;
    if (!height || format == 2u || (select != 0x100u && select != 0x300u) ||
        ((r[MIX / 4] >> 16) & 15u) != 7u || (r[MASK / 4] & mask) != mask)
        return LIB_FALSE;

    const lib_u32 back = (r[TRAJECTORY / 4] & 1u) ? 0u : width - 1u;
    const lib_u32 up = (r[TRAJECTORY / 4] & 2u) ? 0u : height - 1u;
    const lib_u32 x = (r[XY / 4] >> 16) - back, y = (r[XY / 4] & 0xffffu) - up;
    if (clipped(r[LEFT_RIGHT / 4], x) || clipped(r[LEFT_RIGHT / 4], x + width - 1u) ||
        clipped(r[TOP_BOTTOM / 4], y) || clipped(r[TOP_BOTTOM / 4], y + height - 1u))
        return LIB_FALSE;
    const lib_u32 dst = r[DST / 4], src = r[SRC / 4];
    const lib_u32 sx = (r[SOURCE_XY / 4] >> 16) - back;
    const lib_u32 sy = (r[SOURCE_XY / 4] & 0xffffu) - up;
    if (!address(chip, dst, x + width - 1u, y + height - 1u, bytes)) return LIB_FALSE;
    if (select == 0x300u && (src != dst || sx > 8191u || sy > 8191u ||
        !address(chip, src, sx + width - 1u, sy + height - 1u, bytes) ||
        (y == sy && (back ? sx > x : x > sx)))) return LIB_FALSE;
    const lib_u32 color = r[FOREGROUND / 4];
    for (lib_u32 line = 0; line < height; ++line) {
        const lib_u32 i = up ? up - line : line;
        lib_u8 *out = address(chip, dst, x, y + i, bytes);
        if (select == 0x300u) {
            lib_memory_move(out, address(chip, src, sx, sy + i, bytes), width * bytes);
        } else if (bytes == 4u) {
            for (lib_u32 j = 0; j < width; ++j) lib_memory_copy(out + j * 4u, &color, 4u);
        } else {
            for (lib_u32 j = 0; j < width; ++j) lib_memory_copy(out + j * 2u, &color, 2u);
        }
    }
    chip->row = height;
    return LIB_TRUE;
}

void runos_rage_draw(runos_rage *chip, lib_u32 offset)
{
    const lib_u32 *r = chip->words;
    if (offset == SETUP) {
        setup(chip, r[SETUP / 4]);
        return;
    }
    const lib_bool host = offset >= 0x600u && offset < 0x640u;
    if (!host && offset != SIZE) return;
    const lib_u32 width = r[SIZE / 4] >> 16, height = r[SIZE / 4] & 0xffffu;
    const lib_u32 format = r[FORMAT / 4] & 7u;
    if (!width || width > 8192u || height > 8192u || (format < 2u || format == 5u || format > 6u)) return;
    const lib_bool mono = (r[SELECT / 4] >> 16) == 2u;
    const lib_bool stream = mono || ((r[SELECT / 4] >> 8) & 7u) == 2u;
    if (!host) {
        chip->column = 0;
        chip->row = 0;
    }
    if (host != stream) return;
    if (!host && rectangle(chip, width, height, format)) return;
    const lib_u32 count = !host ? width * height : mono ? 32u : format == 2u ? 4u : format == 6u ? 1u : 2u;
    const lib_u32 data = r[offset / 4];
    for (lib_u32 k = 0; k < count && chip->row < height; ++k) {
        const lib_bool ink = !mono || ((data >> (k ^ 7u)) & 1u);
        draw_pixel(chip, ink, data >> ((k & 3u) * (format == 2u ? 8u : 16u) % 32u));
        if (++chip->column == width) {
            chip->column = 0;
            ++chip->row;
            if (mono && ((r[SETUP / 4] >> 20) & 15u) == 12u) k |= 7u;
        }
    }
}
