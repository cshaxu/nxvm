#include "lib/types/memory_interface.h"
#include "display_interface.h"
#include "resources_interface.h"
#include "power_interface.h"

#include "nxvm-hardware/board-base/machine_board_interface.h"

/* BAR2 is independent of the original viewport and mode registers.
 * A bank maps directly into the BAR0 backing. The legacy adapter owns
 * the A0000 decoder and regains its planes on mode exit. */
static void decode_changed(void *owner, lib_bool enabled)
{
    runos_display *display = owner;
    if (display->chip.bank) nxvm_hardware_board_base_set_vga_window(display->board,
        enabled ? nxvm_hardware_chips_svga_window(&display->chip) : LIB_NULL);
}

static lib_status extended_read(void *owner, lib_u16 port, lib_u64 tick, lib_u32 *value)
{
    const runos_display *display = owner;
    (void)tick;
    *value = nxvm_hardware_chips_svga_extended_read(&display->chip, port);
    return LIB_STATUS_OK;
}

static lib_status extended_write(void *owner, lib_u16 port, lib_u8 bytes, lib_u32 value)
{
    runos_display *display = owner;
    lib_u32 bank = display->chip.bank;
    nxvm_hardware_chips_svga_extended_write(&display->chip, port, bytes, value);
    if (display->chip.bank != bank && display->pci.bars[0].enabled)
        nxvm_hardware_board_base_set_vga_window(display->board, nxvm_hardware_chips_svga_window(&display->chip));
    return LIB_STATUS_OK;
}

/* BAR0 is direct pixel memory. Firmware programs scanout through BAR1. */
static lib_status pixels_query(void *owner, lib_u32 address, lib_uptr bytes,
    x86_core_base_machine_memory_access access)
{
    (void)owner;
    (void)access;
    const lib_u32 offset = address & (NXVM_HARDWARE_CHIPS_SVGA_BYTES - 1u);
    return bytes <= NXVM_HARDWARE_CHIPS_SVGA_BYTES - offset ? LIB_STATUS_OK : LIB_STATUS_UNSUPPORTED;
}

static lib_u8 *pixel_address(runos_display *display, lib_u32 address)
{
    return (lib_u8 *)display->chip.pixels + (address & (NXVM_HARDWARE_CHIPS_SVGA_BYTES - 1u));
}

static const lib_u8 *pixel_span(void *owner, lib_u32 address, lib_size bytes)
{
    if (pixels_query(owner, address, bytes, X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ)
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

void runos_display_viewport(runos_display *display, lib_u32 size)
{
    display->viewport = size;
    if (display->armed) nxvm_hardware_board_base_pic_irq_source_assert(display->pci.interrupt);
}

static lib_status port_read(void *owner, lib_u16 port, lib_u64 tick, lib_u32 *value)
{
    (void)tick;
    const runos_display *display = owner;
    if ((port & 12u) == 12u) {
        lib_u32 hint = display->viewport ? display->viewport : display->workspace;
        if (nxvm_hardware_board_base_pic_irq_source_is_asserted(display->pci.interrupt)) hint |= 0x40000000u;
        *value = hint >> (8u * (port & 3u));
    } else *value = nxvm_hardware_chips_svga_read(&display->chip, port);
    return LIB_STATUS_OK;
}

static lib_status port_write(void *owner, lib_u16 port, lib_u8 bytes, lib_u32 value)
{
    runos_display *display = owner;
    /* BAR1+12: mask, enable and synchronize, or acknowledge the latest hint. */
    if ((port & 12u) == 12u) {
        if ((port & 3u) || bytes != 4u) return LIB_STATUS_OK;
        if (value <= 1u) display->armed = value != 0u;
        if (value == 1u) nxvm_hardware_board_base_pic_irq_source_assert(display->pci.interrupt);
        else nxvm_hardware_board_base_pic_irq_source_deassert(display->pci.interrupt);
    } else {
        lib_u32 bank = display->chip.bank;
        nxvm_hardware_chips_svga_write(&display->chip, port, bytes, value);
        if (bank && !display->chip.bank) nxvm_hardware_board_base_set_vga_window(display->board, LIB_NULL);
    }
    return LIB_STATUS_OK;
}

lib_status runos_display_install(x86_core_base_machine_context *core, runos_pci_bus *bus,
    runos_display *display, lib_u32 *pixels)
{
    display->chip.pixels = pixels;
    nxvm_hardware_board_base_pic_irq_source *irq = bus->power ? bus->power->display_irq : LIB_NULL;
    display->pci = (runos_pci_function){
        .interrupt = irq,
        .wired_irq = irq ? RUNOS_DISPLAY_IRQ : 0,
        .identity = 0x00045255u, .class_revision = 0x03000000u,
        .bars = {
            {.bytes = NXVM_HARDWARE_CHIPS_SVGA_BYTES, .owner = display, .prefetch = LIB_TRUE,
                .decode_changed = decode_changed},
            {.bytes = 16u, .owner = display, .io = LIB_TRUE,
                .ports = {.read = port_read, .write = port_write}},
            {.bytes = 32u, .owner = display, .io = LIB_TRUE,
                .ports = {.read = extended_read, .write = extended_write}}
        }
    };
    runos_display_reset(display);
    const x86_core_base_machine_memory_device_route route = {
        .physical_start = RUNOS_PCI_FIRST, .bytes = NXVM_HARDWARE_CHIPS_SVGA_BYTES,
        .callbacks = {pixels_read, pixels_write, pixels_query},
        .mode = X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_CPU_RAM_OVERLAY
    };
    lib_status status = x86_core_base_machine_install_memory_device_routes(core,
        &route, 1u, LIB_NULL, LIB_NULL, display);
    if (status != LIB_STATUS_OK) return status;
    status = x86_core_base_machine_set_memory_device_range(core, display, 0u, 0u);
    if (status != LIB_STATUS_OK) return status;
    status = x86_core_base_machine_set_memory_read_span(core, display, pixel_span);
    if (status == LIB_STATUS_OK) bus->slots[3] = &display->pci;
    return status;
}

void runos_display_reset(runos_display *display)
{
    display->armed = LIB_FALSE;
    nxvm_hardware_board_base_pic_irq_source_deassert(display->pci.interrupt);
    decode_changed(display, LIB_FALSE);
    nxvm_hardware_chips_svga_reset(&display->chip);
}

lib_bool runos_display_active(const runos_display *display)
{
    return display->pci.bars[0].enabled && display->chip.mode != 0;
}

lib_bool runos_display_raster(const runos_display *display, nxvm_hardware_chips_svga_raster *view)
{
    return display->pci.bars[0].enabled && nxvm_hardware_chips_svga_view(&display->chip, display->palette, view);
}
