#include "lib/types/memory_interface.h"
#include "display_interface.h"
#include "resources_interface.h"
#include "power_interface.h"

#include "x86-nxvm/board-base/machine_board_interface.h"

/* BAR2 is independent of the original viewport and mode registers.
 * A bank maps directly into the BAR0 backing. The legacy adapter owns
 * the A0000 decoder and regains its planes on mode exit. */
static void map_bank(runos_surface *chip, lib_u32 bank)
{
    lib_u8 *window = bank ? (lib_u8 *)chip->pixels + ((bank - 1u) << 16) : LIB_NULL;
    x86_nxvm_board_set_vga_window(chip->board, window);
}

/* Suspend the alias with memory decoding, retaining the selected bank. */
static void decode_changed(void *owner, lib_bool enabled)
{
    runos_display *display = owner;
    if (display->chip.bank)
        map_bank(&display->chip, enabled ? display->chip.bank : 0);
}

static lib_bool fits(lib_u32 mode, lib_u32 pitch, lib_u32 origin)
{
    const lib_u32 width = mode & 4095u;
    const lib_u32 height = (mode >> 12) & 4095u;
    const lib_u32 pixel = mode >> 27;
    return pitch >= width && pitch <= 65535u / pixel &&
        origin % pitch <= pitch - width &&
        (lib_u64)origin + (height - 1u) * pitch + width <= RUNOS_DISPLAY_BYTES / pixel;
}

static lib_bool valid_mode(lib_u32 mode)
{
    const lib_u32 width = mode & 4095u;
    const lib_u32 height = (mode >> 12) & 4095u;
    const lib_u32 depth = mode >> 24;
    return width && height && width <= RUNOS_DISPLAY_WIDTH &&
        height <= RUNOS_DISPLAY_HEIGHT && (depth == 8 || depth == 16 || depth == 32);
}

static lib_bool valid_restore(const lib_u32 *state)
{
    if (!state[0]) return !state[1] && !state[2];
    return valid_mode(state[0]) && fits(state[0], state[1], state[2]);
}

static lib_status extended_read(void *owner, lib_u16 port, lib_u64 tick, lib_u32 *value)
{
    const runos_display *display = owner;
    const runos_surface *chip = &display->chip;
    lib_u32 field;
    switch (port & 28u) {
    case 0: field = chip->bank; break;
    case 4: field = chip->period; break;
    case 8: field = chip->pending; break;
    case 12: field = chip->sequence; break;
    case 28: field = valid_restore(chip->candidate); break;
    default: field = 0; break;
    }
    (void)tick;
    *value = field >> (8u * (port & 3u));
    return LIB_STATUS_OK;
}

static lib_status extended_write(void *owner, lib_u16 port, lib_u8 bytes, lib_u32 value)
{
    runos_display *display = owner;
    runos_surface *chip = &display->chip;
    const lib_u32 reg = port & 31u;
    if (bytes != 4u || (reg & 3u)) return LIB_STATUS_OK;
    if (reg >= 16u && reg < 28u) {
        chip->candidate[(reg - 16u) / 4u] = value;
        return LIB_STATUS_OK;
    }
    if (!chip->mode) return LIB_STATUS_OK;
    switch (reg) {
    case 0:
        if (value > RUNOS_DISPLAY_BYTES / 65536u) break;
        chip->bank = value;
        if (display->pci.bars[0].enabled) map_bank(chip, value);
        break;
    case 4:
        if (value >= 10000000u && value <= 40000000u) chip->period = value;
        break;
    case 8:
        if (fits(chip->mode, chip->pitch, value)) chip->pending = value + 1u;
        break;
    }
    return LIB_STATUS_OK;
}

void runos_display_retrace(runos_display *display)
{
    runos_surface *chip = &display->chip;
    if (chip->pending) {
        chip->origin = chip->pending - 1u;
        chip->pending = 0;
    }
    ++chip->sequence;
}

/* BAR0 is direct pixel memory. Firmware programs scanout through BAR1. */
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
    if (pixels_query(owner, address, bytes, X86_CORE_MACHINE_MEMORY_ACCESS_READ)
        != LIB_STATUS_OK) return LIB_NULL;
    return pixel_address(owner, address);
}

static lib_status pixels_read(void *owner, lib_u32 address, lib_uptr dest,
    lib_uptr bytes, lib_bool observe)
{
    (void)observe;
    lib_memory_copy(lib_uptr_to_pointer(dest), pixel_address(owner, address), bytes);
    return LIB_STATUS_OK;
}

static lib_status pixels_write(void *owner, lib_u32 address, lib_uptr source, lib_uptr bytes)
{
    lib_memory_copy(pixel_address(owner, address), lib_uptr_to_pointer(source), bytes);
    return LIB_STATUS_OK;
}

/* Bits 0..11 width, 12..23 height, 24..30 depth. Bit 31 clears VRAM
 * on set and never latches. Zero hands ownership back to standard VGA. */
static void set_mode(runos_surface *chip, lib_u32 value)
{
    const lib_u32 width = value & 4095u;
    if (value && !valid_mode(value & 0x7fffffffu)) return;
    if (value >> 31) lib_memory_set(chip->pixels, 0, RUNOS_DISPLAY_BYTES);
    if (chip->bank) {
        chip->bank = 0;
        map_bank(chip, 0);
    }
    chip->period = RUNOS_FRAME_NS;
    chip->pending = 0;
    chip->pitch = width;
    chip->origin = 0;
    chip->mode = value & 0x7fffffffu;
}

void runos_display_viewport(runos_display *display, lib_u32 size)
{
    runos_surface *chip = &display->chip;
    chip->viewport = size;
    if (chip->armed) x86_nxvm_board_pic_irq_source_assert(chip->interrupt);
}

static lib_status port_read(void *owner, lib_u16 port, lib_u64 tick, lib_u32 *value)
{
    (void)tick;
    const runos_surface *chip = owner;
    /* BAR1 + 12. A tagged viewport temporarily supersedes the boot hint. */
    lib_u32 field;
    switch (port & 12u) {
    case 0: field = chip->mode; break;
    case 4: field = chip->pitch; break;
    case 8: field = chip->origin; break;
    default:
        field = chip->viewport ? chip->viewport : chip->workspace;
        if (x86_nxvm_board_pic_irq_source_is_asserted(chip->interrupt)) field |= 0x40000000u;
        break;
    }
    *value = field >> (8u * (port & 3u));
    return LIB_STATUS_OK;
}

static lib_status port_write(void *owner, lib_u16 port, lib_u8 bytes, lib_u32 value)
{
    if ((port & 3u) || bytes != 4u) return LIB_STATUS_OK;
    runos_surface *chip = owner;
    const lib_u32 reg = port & 15u;
    if (!reg) {
        set_mode(chip, value);
        return LIB_STATUS_OK;
    }
    /* BAR1+12: 0 masks, 1 enables and synchronizes, 2 acknowledges.
     * Keep the latest geometry available after dropping the line. */
    if (reg == 12u) {
        if (value <= 1u) chip->armed = value != 0u;
        if (value == 1u) x86_nxvm_board_pic_irq_source_assert(chip->interrupt);
        else x86_nxvm_board_pic_irq_source_deassert(chip->interrupt);
        return LIB_STATUS_OK;
    }
    if (!chip->mode) return LIB_STATUS_OK;
    const lib_u32 pitch = reg == 4u ? value : chip->pitch;
    const lib_u32 origin = reg == 8u ? value : chip->origin;
    if (!fits(chip->mode, pitch, origin)) return LIB_STATUS_OK;
    chip->pending = 0;
    chip->pitch = pitch;
    chip->origin = origin;
    return LIB_STATUS_OK;
}

lib_status runos_display_install(x86_core_machine *core, runos_pci_bus *bus,
    runos_display *display, lib_u32 *pixels)
{
    display->chip.pixels = pixels;
    display->chip.interrupt = bus->power ? bus->power->display_irq : LIB_NULL;
    runos_display_reset(display);
    display->pci = (runos_pci_function){
        .interrupt = display->chip.interrupt,
        .wired_irq = display->chip.interrupt ? RUNOS_DISPLAY_IRQ : 0,
        .identity = 0x00045255u, .class_revision = 0x03000000u,
        .bars = {
            {.bytes = RUNOS_DISPLAY_BYTES, .owner = display, .prefetch = LIB_TRUE,
                .decode_changed = decode_changed},
            {.bytes = 16u, .owner = &display->chip, .io = LIB_TRUE,
                .ports = {.read = port_read, .write = port_write}},
            {.bytes = 32u, .owner = display, .io = LIB_TRUE,
                .ports = {.read = extended_read, .write = extended_write}}
        }
    };
    const x86_core_machine_memory_device_route route = {
        .physical_start = RUNOS_PCI_FIRST, .bytes = RUNOS_DISPLAY_BYTES,
        .callbacks = {pixels_read, pixels_write, pixels_query},
        .mode = X86_CORE_MACHINE_MEMORY_PROVIDER_CPU_RAM_OVERLAY
    };
    lib_status status = x86_core_machine_install_memory_device_routes(core,
        &route, 1u, LIB_NULL, LIB_NULL, display);
    if (status != LIB_STATUS_OK) return status;
    status = x86_core_machine_set_memory_device_range(core, display, 0u, 0u);
    if (status != LIB_STATUS_OK) return status;
    status = x86_core_machine_set_memory_read_span(core, display, pixel_span);
    if (status == LIB_STATUS_OK) bus->slots[3] = &display->pci;
    return status;
}

void runos_display_reset(runos_display *display)
{
    lib_memory_set(display->chip.candidate, 0, sizeof(display->chip.candidate));
    display->chip.armed = LIB_FALSE;
    x86_nxvm_board_pic_irq_source_deassert(display->chip.interrupt);
    set_mode(&display->chip, 0);
}

lib_bool runos_display_active(const runos_display *display)
{
    return display->pci.bars[0].enabled && display->chip.mode != 0;
}

lib_bool runos_display_raster(const runos_display *display, runos_raster *view)
{
    if (!runos_display_active(display)) return LIB_FALSE;
    const lib_u32 mode = display->chip.mode;
    const lib_u32 width = mode & 4095u;
    const lib_u32 depth = mode >> 24;
    const lib_u8 *start = (const lib_u8 *)display->chip.pixels + display->chip.origin * (depth / 8u);
    *view = (runos_raster){(const lib_u32 *)start, depth == 8 ? display->chip.palette : LIB_NULL,
        width, (mode >> 12) & 4095u, display->chip.pitch, depth};
    return LIB_TRUE;
}
