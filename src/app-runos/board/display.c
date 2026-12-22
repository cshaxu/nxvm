#include "display_interface.h"
#include "resources_interface.h"

/* BAR0: linear aperture. BAR1: block I/O. BAR2: register pages. */
static lib_status pixels_query(void *owner, lib_u32 address, lib_uptr bytes,
    x86_core_machine_memory_access access)
{
    (void)owner;
    (void)access;
    const lib_u32 offset = address & (RUNOS_DISPLAY_BYTES - 1u);
    return bytes <= RUNOS_DISPLAY_BYTES - offset ? LIB_STATUS_OK : LIB_STATUS_UNSUPPORTED;
}

static lib_u8 *pixel_address(runos_display *display, lib_u32 address)
{
    return (lib_u8 *)display->chip.pixels + (address & (RUNOS_DISPLAY_BYTES - 1u));
}

static const lib_u8 *pixel_span(void *owner, lib_u32 address, lib_size bytes)
{
    if (address & RUNOS_DISPLAY_BYTES) return LIB_NULL;
    if (pixels_query(owner, address, bytes, X86_CORE_MACHINE_MEMORY_ACCESS_READ)
        != LIB_STATUS_OK) return LIB_NULL;
    return pixel_address(owner, address);
}

static lib_status pixels_read(void *owner, lib_u32 address, lib_uptr dest,
    lib_uptr bytes, lib_bool observe)
{
    (void)observe;
    if (address & RUNOS_DISPLAY_BYTES) {
        lib_u8 *output = lib_uptr_to_pointer(dest);
        for (lib_uptr i = 0; i < bytes; ++i)
            output[i] = *pixel_address(owner, (address + (lib_u32)i) ^ 3u);
    } else lib_memory_copy(lib_uptr_to_pointer(dest), pixel_address(owner, address), bytes);
    return LIB_STATUS_OK;
}

static lib_status pixels_write(void *owner, lib_u32 address, lib_uptr source, lib_uptr bytes)
{
    if (address & RUNOS_DISPLAY_BYTES) {
        const lib_u8 *input = lib_uptr_to_pointer(source);
        for (lib_uptr i = 0; i < bytes; ++i)
            *pixel_address(owner, (address + (lib_u32)i) ^ 3u) = input[i];
    } else lib_memory_copy(pixel_address(owner, address), lib_uptr_to_pointer(source), bytes);
    return LIB_STATUS_OK;
}

static lib_status control_query(void *owner, lib_u32 address, lib_uptr bytes,
    x86_core_machine_memory_access access)
{
    (void)owner;
    (void)access;
    return bytes <= 4u - (address & 3u) ? LIB_STATUS_OK : LIB_STATUS_UNSUPPORTED;
}

static lib_u8 dac_read(runos_rage *chip, lib_bool observe)
{
    const lib_u16 index = chip->read_index;
    if (!observe) chip->read_index = (index + 1u) % 768u;
    return (lib_u8)(chip->palette[index / 3u] >> (16u - 8u * (index % 3u)));
}

static lib_u32 read_register(runos_rage *chip, lib_u32 offset, lib_bool observe)
{
    lib_u32 value = chip->words[offset / 4u];
    /* CRTC_VLINE_CRNT_VLINE and CRTC_INT_CNTL share the scanout phase.
     * The programmed compare line stays independent of the live counter. */
    const lib_u32 reg = offset & ~3u;
    if (reg == 0x410u || reg == 0x418u) {
        const lib_u32 vertical = chip->words[0x408 / 4];
        const lib_u32 total = (vertical & 0x7ffu) + 1u;
        const lib_u32 visible = ((vertical >> 16) & 0x7ffu) + 1u;
        const lib_u64 period = RUNOS_FRAME_NS;
        const lib_u32 line = (lib_u32)((chip->raster_time(chip->clock) % period) * total / period);
        if (reg == 0x410u) value = (value & 0xffffu) | (line << 16);
        else value = (value & ~1u) | (line >= visible);
    }
    switch (offset) {
    case 0x478:
    case 0x479: return runos_ddc_gpio(&chip->monitor, value, offset & 3u);
    case 0x4c1: return dac_read(chip, observe);
    case 0x4e0: return 0x4749u;
    case 0xffc: return 0x32534f52u; /* RunOS coherent aperture v2, MMIO only. */
    case 0x738: return 16u << 16; /* Synchronous issue, all slots free. */
    default: return value >> ((offset & 3u) * 8u);
    }
}

static void write_register(runos_rage *chip, lib_u32 offset, lib_u32 value, lib_u32 bytes)
{
    const lib_u32 shift = (offset & 3u) * 8u;
    const lib_u32 mask = (LIB_UINT32_MAX >> (32u - bytes * 8u)) << shift;
    lib_u32 *word = &chip->words[offset / 4u];
    *word = (*word & ~mask) | ((value << shift) & mask);
    switch (offset) {
    case 0x478:
    case 0x479:
    case 0x47b: {
        const lib_u8 pins = (lib_u8)((*word >> 8) | ~(*word >> 24));
        runos_ddc_drive(&chip->monitor, (pins & 32u) != 0, (pins & 16u) != 0);
        break;
    }
    case 0x4c0: chip->write_index = (value & 255u) * 3u; break;
    case 0x4c1: {
        chip->native_palette = LIB_TRUE;
        const lib_u16 index = chip->write_index;
        const lib_u32 bit = 16u - 8u * (index % 3u);
        lib_u32 *color = &chip->palette[index / 3u];
        *color = (*color & ~(255u << bit)) | ((value & 255u) << bit);
        chip->write_index = (index + 1u) % 768u;
        break;
    }
    case 0x4c3: chip->read_index = (value & 255u) * 3u; break;
    default:
        if (offset >= 0x500u) runos_rage_draw(chip, offset);
    }
}

static lib_status control_read(void *owner, lib_u32 address, lib_uptr dest,
    lib_uptr bytes, lib_bool observe)
{
    const lib_u32 value = read_register(owner, address & 4095u, observe);
    lib_memory_copy(lib_uptr_to_pointer(dest), &value, bytes);
    return LIB_STATUS_OK;
}

static lib_status control_write(void *owner, lib_u32 address, lib_uptr source, lib_uptr bytes)
{
    lib_u32 value = 0;
    lib_memory_copy(&value, lib_uptr_to_pointer(source), bytes);
    write_register(owner, address & 4095u, value, (lib_u32)bytes);
    return LIB_STATUS_OK;
}

static lib_status port_read(void *owner, lib_u16 port, lib_u64 tick, lib_u32 *value)
{
    (void)tick;
    *value = read_register(owner, 0x400u + (port & 255u), LIB_FALSE);
    return LIB_STATUS_OK;
}

static lib_status port_write(void *owner, lib_u16 port, lib_u8 bytes, lib_u32 value)
{
    if (bytes <= 4u - (port & 3u))
        write_register(owner, 0x400u + (port & 255u), value, bytes);
    return LIB_STATUS_OK;
}

static lib_status install_bar(x86_core_machine *core, const runos_pci_bar *bar,
    x86_core_machine_memory_device_callbacks callbacks, x86_core_machine_memory_provider_mode mode)
{
    const x86_core_machine_memory_device_route route = {
        .physical_start = RUNOS_PCI_FIRST, .bytes = bar->bytes,
        .callbacks = callbacks, .mode = mode
    };
    const lib_status status = x86_core_machine_install_memory_device_routes(core,
        &route, 1u, LIB_NULL, LIB_NULL, bar->owner);
    if (status != LIB_STATUS_OK) return status;
    return x86_core_machine_set_memory_device_range(core, bar->owner, 0u, 0u);
}

lib_status runos_display_install(x86_core_machine *core, runos_pci_bus *bus,
    runos_display *display, lib_u32 *pixels)
{
    display->chip.pixels = pixels;
    runos_display_reset(display);
    display->pci = (runos_pci_function){
        .identity = 0x47491002u, .class_revision = 0x03000000u,
        .bars = {
            {.bytes = 2u * RUNOS_DISPLAY_BYTES, .owner = display, .prefetch = LIB_TRUE},
            {.bytes = 256u, .owner = &display->chip, .io = LIB_TRUE,
                .ports = {.read = port_read, .write = port_write}},
            {.bytes = 4096u, .owner = &display->chip}
        }
    };
    const x86_core_machine_memory_device_callbacks memory = {pixels_read, pixels_write, pixels_query};
    const x86_core_machine_memory_device_callbacks registers = {control_read, control_write, control_query};
    lib_status status = install_bar(core, &display->pci.bars[0], memory,
        X86_CORE_MACHINE_MEMORY_PROVIDER_CPU_RAM_OVERLAY);
    if (status != LIB_STATUS_OK) return status;
    status = x86_core_machine_set_memory_read_span(core, display, pixel_span);
    if (status != LIB_STATUS_OK) return status;
    status = install_bar(core, &display->pci.bars[2], registers,
        X86_CORE_MACHINE_MEMORY_PROVIDER_OVERLAY);
    if (status == LIB_STATUS_OK) bus->slots[3] = &display->pci;
    return status;
}

void runos_display_reset(runos_display *display)
{
    display->chip = (runos_rage){
        .raster_time = display->chip.raster_time, .clock = display->chip.clock,
        .pixels = display->chip.pixels,
        .words = {[0x4b0 / 4] = 11u, [0x4dc / 4] = 2u, [0x4e4 / 4] = 4u}
    };
}

lib_bool runos_display_active(const runos_display *display)
{
    return display->pci.bars[0].enabled &&
        (display->chip.words[0x41c / 4] & 0x03000000u) == 0x03000000u;
}

/* The driver has already moved the base past vertically clipped lines. */
static void read_cursor(const runos_rage *chip, runos_cursor *cursor)
{
    const lib_u32 *r = chip->words;
    if (!(r[0x4d0 / 4] & 0x80u)) return;
    const lib_u32 start = (r[0x468 / 4] & 0xfffffu) * 8u;
    const lib_u32 skip = r[0x470 / 4];
    const lib_u32 rows = 64u - ((skip >> 16) & 63u);
    if (start > RUNOS_DISPLAY_BYTES - rows * 16u) return;
    const lib_u32 position = r[0x46c / 4];
    *cursor = (runos_cursor){
        .bits = (const lib_u8 *)chip->pixels + start,
        .x = position & 0x7ffu, .y = (position >> 16) & 0x7ffu,
        .skip = skip & 63u, .rows = rows,
        .color = {r[0x460 / 4], r[0x464 / 4]}
    };
}

/* Stock ATI DirectDraw programs the planar 4:2:0 scaler with inclusive
 * destination coordinates, 12 fractional bits and a desktop color key. */
static void read_video(const runos_rage *chip, runos_video_plane *plane)
{
    const lib_u32 *r = chip->words;
    if ((r[0x024 / 4] & 0xc0000000u) != 0xc0000000u ||
        (r[0x048 / 4] >> 16 & 15u) != 10u || (r[0x018 / 4] & 0xffu) != 0x50u)
        return;

    const lib_u32 pitch = r[0x03c / 4] & 0xfffu;
    const lib_u32 width = r[0x028 / 4] >> 16;
    const lib_u32 height = r[0x028 / 4] & 0xffffu;
    const lib_u32 size = pitch * height;
    const lib_u32 y = r[0x034 / 4], u = r[0x1d4 / 4], v = r[0x1d8 / 4];
    if (!width || !height || width > pitch || ((pitch | height) & 1u) ||
        size > RUNOS_DISPLAY_BYTES || y > RUNOS_DISPLAY_BYTES - size ||
        u > RUNOS_DISPLAY_BYTES - size / 4u || v > RUNOS_DISPLAY_BYTES - size / 4u)
        return;
    const lib_u8 *ram = (const lib_u8 *)chip->pixels;
    *plane = (runos_video_plane){
        ram + y, ram + u, ram + v,
        r[0] >> 16 & 0x7ffu, r[0] & 0x7ffu, r[1] >> 16 & 0x7ffu, r[1] & 0x7ffu,
        width, height, pitch, r[0x020 / 4] >> 16, r[0x020 / 4] & 0xffffu,
        r[0x010 / 4], r[0x014 / 4]
    };
}

lib_bool runos_display_raster(const runos_display *display, runos_raster *view)
{
    const lib_u32 *r = display->chip.words;
    const lib_u32 format = (r[0x41c / 4] >> 8) & 7u;
    const lib_u32 width = (((r[0x400 / 4] >> 16) & 255u) + 1u) * 8u;
    const lib_u32 height = ((r[0x408 / 4] >> 16) & 2047u) + 1u;
    const lib_u32 pitch = (r[0x414 / 4] >> 22) * 8u;
    const lib_u32 start = (r[0x414 / 4] & 0xfffffu) * 8u;
    const lib_u32 bytes = format == 2u ? 1u : format > 4u ? format - 2u : 2u;
    const lib_u32 end = start + ((height - 1u) * pitch + width) * bytes;
    if ((format < 2u || format > 6u) || width > RUNOS_DISPLAY_WIDTH ||
        height > RUNOS_DISPLAY_HEIGHT || pitch < width || end > RUNOS_DISPLAY_BYTES)
        return LIB_FALSE;
    *view = (runos_raster){display->chip.pixels + start / 4u,
        format == 2u ? display->chip.palette : LIB_NULL, width, height, pitch, format, {0}, {0}};
    read_video(&display->chip, &view->video);
    read_cursor(&display->chip, &view->cursor);
    return LIB_TRUE;
}
