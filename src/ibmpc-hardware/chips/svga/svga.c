#include "ibmpc-hardware/chips/svga/svga_interface.h"
#include "lib/types/memory_interface.h"

static lib_bool ibmpc_hardware_chips_svga_fits(lib_u32 mode, lib_u32 pitch, lib_u32 origin, lib_u32 bytes)
{
    const lib_u32 width = mode & 4095u;
    const lib_u32 height = (mode >> 12) & 4095u;
    const lib_u32 pixel = mode >> 27;
    return pitch >= width && pitch <= 65535u / pixel &&
        origin % pitch <= pitch - width &&
        (lib_u64)origin + (height - 1u) * pitch + width <= bytes / pixel;
}

static lib_bool ibmpc_hardware_chips_svga_valid_mode(lib_u32 mode)
{
    const lib_u32 width = mode & 4095u;
    const lib_u32 height = (mode >> 12) & 4095u;
    const lib_u32 depth = mode >> 24;
    return width && height && width <= IBMPC_HARDWARE_CHIPS_SVGA_WIDTH &&
        height <= IBMPC_HARDWARE_CHIPS_SVGA_HEIGHT && (depth == 8 || depth == 16 || depth == 32);
}

static lib_bool ibmpc_hardware_chips_svga_valid_restore(const ibmpc_hardware_chips_svga_device *chip)
{
    const lib_u32 *state = chip->candidate;
    if (!state[0]) return !state[1] && !state[2];
    return ibmpc_hardware_chips_svga_valid_mode(state[0]) &&
        ibmpc_hardware_chips_svga_fits(state[0], state[1], state[2], chip->bytes);
}

lib_u32 ibmpc_hardware_chips_svga_extended_read(const ibmpc_hardware_chips_svga_device *chip, lib_u16 port)
{
    lib_u32 field;
    switch (port & 28u) {
    case 0: field = chip->bank; break;
    case 4: field = chip->period; break;
    case 8: field = chip->pending; break;
    case 12: field = chip->sequence; break;
    case 16: field = chip->bytes; break;
    case 28: field = ibmpc_hardware_chips_svga_valid_restore(chip); break;
    default: field = 0; break;
    }
    return field >> (8u * (port & 3u));
}

void ibmpc_hardware_chips_svga_extended_write(ibmpc_hardware_chips_svga_device *chip, lib_u16 port, lib_u8 bytes, lib_u32 value)
{
    const lib_u32 reg = port & 31u;
    if (bytes != 4u || (reg & 3u)) return;
    if (reg >= 16u && reg < 28u) {
        chip->candidate[(reg - 16u) / 4u] = value;
        return;
    }
    if (!chip->mode) return;
    switch (reg) {
    case 0:
        if (value > chip->bytes / 65536u) break;
        chip->bank = value;
        break;
    case 4:
        if (value >= 10000000u && value <= 40000000u) chip->period = value;
        break;
    case 8:
        if (ibmpc_hardware_chips_svga_fits(chip->mode, chip->pitch, value, chip->bytes)) chip->pending = value + 1u;
        break;
    }
}

void ibmpc_hardware_chips_svga_retrace(ibmpc_hardware_chips_svga_device *chip)
{
    if (chip->pending) {
        chip->origin = chip->pending - 1u;
        chip->pending = 0;
    }
    ++chip->sequence;
}

/* Bits 0..11 width, 12..23 height, 24..30 depth. Bit 31 clears VRAM
 * on set and never latches. Zero hands ownership back to standard VGA. */
static void ibmpc_hardware_chips_svga_set_mode(ibmpc_hardware_chips_svga_device *chip, lib_u32 value)
{
    const lib_u32 width = value & 4095u;
    if (value && !ibmpc_hardware_chips_svga_valid_mode(value & 0x7fffffffu)) return;
    if (value >> 31) lib_memory_set(chip->pixels, 0, chip->bytes);
    chip->bank = 0;
    chip->period = IBMPC_HARDWARE_CHIPS_SVGA_FRAME_NS;
    chip->pending = 0;
    chip->pitch = width;
    chip->origin = 0;
    chip->mode = value & 0x7fffffffu;
}

void ibmpc_hardware_chips_svga_reset(ibmpc_hardware_chips_svga_device *chip)
{
    lib_memory_set(chip->candidate, 0, sizeof(chip->candidate));
    ibmpc_hardware_chips_svga_set_mode(chip, 0);
}

lib_u32 ibmpc_hardware_chips_svga_read(const ibmpc_hardware_chips_svga_device *chip, lib_u16 port)
{
    lib_u32 field;
    switch (port & 12u) {
    case 0: field = chip->mode; break;
    case 4: field = chip->pitch; break;
    case 8: field = chip->origin; break;
    default: return 0;
    }
    return field >> (8u * (port & 3u));
}

void ibmpc_hardware_chips_svga_write(ibmpc_hardware_chips_svga_device *chip, lib_u16 port, lib_u8 bytes, lib_u32 value)
{
    if ((port & 3u) || bytes != 4u) return;
    const lib_u32 reg = port & 15u;
    if (!reg) {
        ibmpc_hardware_chips_svga_set_mode(chip, value);
        return;
    }
    if (!chip->mode || reg == 12u) return;
    const lib_u32 pitch = reg == 4u ? value : chip->pitch;
    const lib_u32 origin = reg == 8u ? value : chip->origin;
    if (!ibmpc_hardware_chips_svga_fits(chip->mode, pitch, origin, chip->bytes)) return;
    chip->pending = 0;
    chip->pitch = pitch;
    chip->origin = origin;
}

lib_u8 *ibmpc_hardware_chips_svga_window(const ibmpc_hardware_chips_svga_device *chip)
{
    return chip->bank ? (lib_u8 *)chip->pixels + ((chip->bank - 1u) << 16) : LIB_NULL;
}

lib_bool ibmpc_hardware_chips_svga_view(const ibmpc_hardware_chips_svga_device *chip, const lib_u32 *palette, ibmpc_hardware_chips_svga_raster *view)
{
    if (!chip->mode) return LIB_FALSE;
    const lib_u32 mode = chip->mode;
    const lib_u32 width = mode & 4095u;
    const lib_u32 depth = mode >> 24;
    const lib_u8 *start = (const lib_u8 *)chip->pixels + chip->origin * (depth / 8u);
    *view = (ibmpc_hardware_chips_svga_raster){start, depth == 8 ? palette : LIB_NULL,
        width, (mode >> 12) & 4095u, chip->pitch, depth};
    return LIB_TRUE;
}
