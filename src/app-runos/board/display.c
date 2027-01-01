#include "lib/types/memory_interface.h"
#include "display_interface.h"
#include "resources_interface.h"
#include "power_interface.h"

#include "ibmpc-hardware/board-base/machine_board_interface.h"

/* BAR2 is independent of the original viewport and mode registers.
 * A bank maps directly into the BAR0 backing. The legacy adapter owns
 * the A0000 decoder and regains its planes on mode exit. */
static void app_runos_board_decode_changed(void *owner, lib_bool enabled)
{
    app_runos_board_display *display = owner;
    if (!enabled) {
        display->resizing = LIB_FALSE;
        display->control.damage.bytes = 0;
        display->control.sampled = LIB_FALSE;
    }
    if (display->chip.bank) ibmpc_hardware_board_base_set_vga_window(display->board,
        enabled ? ibmpc_hardware_chips_svga_window(&display->chip) : LIB_NULL);
}

static lib_status app_runos_board_extended_read(void *owner, lib_u16 port, lib_u64 tick, lib_u32 *value)
{
    const app_runos_board_display *display = owner;
    (void)tick;
    *value = ibmpc_hardware_chips_svga_extended_read(&display->chip, port);
    return LIB_STATUS_OK;
}

static lib_status app_runos_board_extended_write(void *owner, lib_u16 port, lib_u8 bytes, lib_u32 value)
{
    app_runos_board_display *display = owner;
    lib_u32 bank = display->chip.bank;
    /* Enhanced scanout owns the primary. A legacy restore must not
     * replace its geometry underneath an active allocation. */
    if (display->control.active) return LIB_STATUS_OK;
    ibmpc_hardware_chips_svga_extended_write(&display->chip, port, bytes, value);
    if (display->chip.bank != bank && display->pci.bars[0].enabled) {
        /* A bank can write the same pixels between two linear samples. */
        display->control.sampled = LIB_FALSE;
        ibmpc_hardware_board_base_set_vga_window(display->board, ibmpc_hardware_chips_svga_window(&display->chip));
    }
    return LIB_STATUS_OK;
}

/* BAR0 is direct pixel memory. Firmware programs scanout through BAR1. */
static lib_status app_runos_board_pixels_query(void *owner, lib_u32 address, lib_uptr bytes,
    x86_core_base_machine_memory_access access)
{
    const app_runos_board_display *display = owner;
    (void)access;
    const lib_u32 offset = address & (display->pci.bars[0].bytes - 1u);
    return offset < display->chip.bytes && bytes <= display->chip.bytes - offset
        ? LIB_STATUS_OK : LIB_STATUS_UNSUPPORTED;
}

static lib_u8 *app_runos_board_pixel_address(app_runos_board_display *display, lib_u32 address)
{
    return (lib_u8 *)display->chip.pixels + (address & (display->pci.bars[0].bytes - 1u));
}

static const lib_u8 *app_runos_board_pixel_span(void *owner, lib_u32 address, lib_size bytes)
{
    if (app_runos_board_pixels_query(owner, address, bytes, X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ)
        != LIB_STATUS_OK) return LIB_NULL;
    return app_runos_board_pixel_address(owner, address);
}

static lib_status app_runos_board_pixels_read(void *owner, lib_u32 address, lib_uptr dest,
    lib_uptr bytes, lib_bool observe)
{
    (void)observe;
    lib_memory_copy(lib_uptr_to_pointer(dest), app_runos_board_pixel_address(owner, address), bytes);
    return LIB_STATUS_OK;
}

static lib_status app_runos_board_pixels_write(void *owner, lib_u32 address, lib_uptr source, lib_uptr bytes)
{
    app_runos_board_display *display = owner;
    display->control.sampled = LIB_FALSE;
    display->control.damage.bytes = 0;
    lib_memory_copy(app_runos_board_pixel_address(display, address), lib_uptr_to_pointer(source), bytes);
    return LIB_STATUS_OK;
}

void app_runos_board_display_viewport(app_runos_board_display *display, lib_u32 size)
{
    display->viewport = size;
    if (!size) display->resizing = LIB_FALSE;
    if (display->control.active) {
        display->control.pending |= APP_RUNOS_BOARD_VIEWPORT;
        app_runos_board_display_interrupt(display);
    } else if (display->armed) ibmpc_hardware_board_base_pic_irq_source_assert(display->pci.interrupt);
}

lib_u32 app_runos_board_display_origin(const app_runos_board_display *display)
{
    return display->control.surface + ibmpc_hardware_chips_svga_read(&display->chip, 8u);
}

static lib_status app_runos_board_port_read(void *owner, lib_u16 port, lib_u64 tick, lib_u32 *value)
{
    (void)tick;
    const app_runos_board_display *display = owner;
    if ((port & 12u) == 12u) {
        lib_u32 hint = display->viewport ? display->viewport : display->workspace;
        if (!display->control.active && ibmpc_hardware_board_base_pic_irq_source_is_asserted(display->pci.interrupt)) hint |= 0x40000000u;
        *value = hint >> (8u * (port & 3u));
    } else if ((port & 12u) == 8u) {
        *value = app_runos_board_display_origin(display) >> (8u * (port & 3u));
    } else *value = ibmpc_hardware_chips_svga_read(&display->chip, port);
    return LIB_STATUS_OK;
}

/* A viewport IRQ is a suggestion. Only an acknowledgement while scanning
 * a different linear mode starts a handoff. The guest can drop linear scanout
 * before setting the next mode, exposing the underlying VGA in between. */
static void app_runos_board_viewport_ack(app_runos_board_display *display)
{
    ibmpc_hardware_chips_svga_raster view;
    if (!ibmpc_hardware_board_base_pic_irq_source_is_asserted(display->pci.interrupt) ||
        !app_runos_board_display_raster(display, &view)) return;
    const lib_u32 target = display->viewport & 0x3fffffffu;
    display->resizing = target && target != (view.width | (view.height << 16));
}

/* An enhanced primary starts at a VRAM allocation, not a column in
 * a VBE virtual scanline. BAR1 still counts pixels from BAR0. */
static void app_runos_board_scanout_write(app_runos_board_display *display, lib_u16 port, lib_u8 bytes, lib_u32 value)
{
    ibmpc_hardware_chips_svga_device *chip = &display->chip;
    display->control.sampled = LIB_FALSE;
    const lib_u32 pitch = chip->pitch;
    const lib_u32 reg = port & 15u;
    const lib_u32 pixel = (chip->mode >> 24) / 8u;
    if (reg == 8u && bytes == 4u && display->control.active && pixel >= 2u) {
        ibmpc_hardware_chips_svga_raster view;
        (void)ibmpc_hardware_chips_svga_view(chip, display->palette, &view);
        if ((lib_u64)value + (view.height - 1u) * view.stride + view.width > chip->bytes / pixel) return;
        display->control.next_surface = 0;
        display->control.surface = value;
        value = 0;
    }
    if (reg != 8u) display->control.damage.bytes = 0;
    ibmpc_hardware_chips_svga_write(chip, port, bytes, value);
    if (pitch != chip->pitch || (!reg && bytes == 4u && chip->mode == (value & 0x7fffffffu))) {
        display->control.surface = 0;
        display->control.next_surface = 0;
    }
}

lib_bool app_runos_board_display_retrace(app_runos_board_display *display)
{
    app_runos_board_control *control = &display->control;
    /* Zero is idle. A posted page may itself begin at byte zero. */
    if (control->next_surface) {
        const lib_u32 origin = control->next_surface - 1u;
        control->next_surface = 0;
        app_runos_board_scanout_write(display, 8, 4, origin);
    }
    if (display->chip.pending) {
        control->surface = 0;
        control->sampled = LIB_FALSE;
    }
    ibmpc_hardware_chips_svga_retrace(&display->chip);
    if (!(control->mask & APP_RUNOS_BOARD_VSYNC)) return LIB_FALSE;
    /* Hiding the WDDM source stops fetches, not the vertical clock.
     * Keep the last latched address until a surface is visible again. */
    if (display->chip.mode)
        control->scanout = app_runos_board_display_origin(display) * ((display->chip.mode >> 24) / 8u);
    control->pending |= APP_RUNOS_BOARD_VSYNC;
    app_runos_board_display_interrupt(display);
    return LIB_TRUE;
}

static lib_status app_runos_board_port_write(void *owner, lib_u16 port, lib_u8 bytes, lib_u32 value)
{
    app_runos_board_display *display = owner;
    /* BAR1+12: mask, enable and synchronize, or acknowledge the latest hint. */
    if ((port & 12u) == 12u) {
        if (display->control.active || (port & 3u) || bytes != 4u) return LIB_STATUS_OK;
        if (value <= 1u) display->armed = value != 0u;
        if (value == 2u) app_runos_board_viewport_ack(display);
        else display->resizing = LIB_FALSE;
        if (value == 1u) ibmpc_hardware_board_base_pic_irq_source_assert(display->pci.interrupt);
        else ibmpc_hardware_board_base_pic_irq_source_deassert(display->pci.interrupt);
    } else {
        const lib_u32 mode = display->chip.mode;
        lib_u32 bank = display->chip.bank;
        app_runos_board_scanout_write(display, port, bytes, value);
        /* A new mode commits. A second drop explicitly selects VGA. */
        if (!(port & 15u) && bytes == 4u && (value || !mode)) display->resizing = LIB_FALSE;
        if (bank && !display->chip.bank) ibmpc_hardware_board_base_set_vga_window(display->board, LIB_NULL);
    }
    return LIB_STATUS_OK;
}

lib_status app_runos_board_display_install(x86_core_base_machine_context *core, app_runos_board_pci_bus *bus,
    app_runos_board_display *display, lib_u32 *pixels, lib_u32 bytes)
{
    /* Only PCI sizing rounds up. The Machine route ends at the last backed page. */
    lib_u32 aperture = IBMPC_HARDWARE_CHIPS_SVGA_MIN_BYTES;
    while (aperture < bytes) aperture *= 2u;
    display->chip.pixels = pixels;
    display->chip.bytes = bytes;
    ibmpc_hardware_board_base_pic_irq_source *irq = bus->power ? bus->power->display_irq : LIB_NULL;
    display->pci = (app_runos_board_pci_function){
        .interrupt = irq, .master_capable = LIB_TRUE,
        .wired_irq = irq ? APP_RUNOS_BOARD_DISPLAY_IRQ : 0,
        .identity = 0x00045255u, .class_revision = 0x03000000u,
        .bars = {
            {.bytes = aperture, .decoded_bytes = bytes, .owner = display, .prefetch = LIB_TRUE,
                .decode_changed = app_runos_board_decode_changed},
            {.bytes = 16u, .owner = display, .io = LIB_TRUE,
                .ports = {.read = app_runos_board_port_read, .write = app_runos_board_port_write}},
            {.bytes = 32u, .owner = display, .io = LIB_TRUE,
                .ports = {.read = app_runos_board_extended_read, .write = app_runos_board_extended_write}}
        }
    };
    display->control = (app_runos_board_control){0};
    app_runos_board_display_reset(display);
    const x86_core_base_machine_memory_device_route route = {
        .physical_start = APP_RUNOS_BOARD_HIGH_PCI_FIRST, .bytes = bytes,
        .callbacks = {app_runos_board_pixels_read, app_runos_board_pixels_write, app_runos_board_pixels_query},
        .mode = X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_CPU_TRACKED_RAM_OVERLAY
    };
    lib_status status = x86_core_base_machine_install_memory_device_routes(core,
        &route, 1u, LIB_NULL, LIB_NULL, display);
    if (status != LIB_STATUS_OK) return status;
    status = x86_core_base_machine_set_memory_device_range(core, display, 0u, 0u);
    if (status != LIB_STATUS_OK) return status;
    status = x86_core_base_machine_set_memory_read_span(core, display, app_runos_board_pixel_span);
    if (status == LIB_STATUS_OK) status = app_runos_board_control_install(bus, display);
    if (status == LIB_STATUS_OK) bus->slots[3] = &display->pci;
    return status;
}

void app_runos_board_display_reset(app_runos_board_display *display)
{
    if (display->control.active) display->pci.bars[3].decode_changed(&display->control, LIB_FALSE);
    display->armed = LIB_FALSE;
    display->resizing = LIB_FALSE;
    ibmpc_hardware_board_base_pic_irq_source_deassert(display->pci.interrupt);
    app_runos_board_decode_changed(display, LIB_FALSE);
    ibmpc_hardware_chips_svga_reset(&display->chip);
}

lib_bool app_runos_board_display_active(const app_runos_board_display *display)
{
    return display->pci.bars[0].enabled && display->chip.mode != 0;
}

lib_bool app_runos_board_display_raster(const app_runos_board_display *display, ibmpc_hardware_chips_svga_raster *view)
{
    if (!display->pci.bars[0].enabled || !ibmpc_hardware_chips_svga_view(&display->chip, display->palette, view))
        return LIB_FALSE;
    if (display->control.surface)
        view->pixels = (const lib_u8 *)display->chip.pixels + display->control.surface * (view->format / 8u);
    return LIB_TRUE;
}
