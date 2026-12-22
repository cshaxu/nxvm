#include "display_interface.h"
#include "resources_interface.h"

/* One linear BAR. Firmware I/O and miniport MMIO share the same latch. */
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

static lib_status control_query(void *owner, lib_u32 address, lib_uptr bytes,
    x86_core_machine_memory_access access)
{
    (void)owner;
    (void)access;
    return bytes <= 4u - (address & 3u) ? LIB_STATUS_OK : LIB_STATUS_UNSUPPORTED;
}

/* Bits 0..11 width, 12..23 height, 24..30 depth. Bit 31 clears VRAM
 * on set and never latches. Zero hands ownership back to standard VGA. */
static void set_mode(runos_surface *chip, lib_u32 value)
{
    const lib_u32 width = value & 4095u;
    const lib_u32 height = (value >> 12) & 4095u;
    const lib_u32 depth = (value >> 24) & 127u;
    if (value && (!width || !height || width > RUNOS_DISPLAY_WIDTH ||
        height > RUNOS_DISPLAY_HEIGHT || (depth != 8 && depth != 16 && depth != 32))) return;
    if (value >> 31) lib_memory_set(chip->pixels, 0, RUNOS_DISPLAY_BYTES);
    chip->mode = value & 0x7fffffffu;
}

static lib_status control_read(void *owner, lib_u32 address, lib_uptr dest,
    lib_uptr bytes, lib_bool observe)
{
    (void)observe;
    const runos_surface *chip = owner;
    const lib_u32 reg = address & 4092u;
    const lib_u32 word = !reg ? chip->mode :
        reg == 4u ? 0x33534f52u : reg == 8u ? chip->workspace : 0u;
    const lib_u32 value = word >> ((address & 3u) * 8u);
    lib_memory_copy(lib_uptr_to_pointer(dest), &value, bytes);
    return LIB_STATUS_OK;
}

static lib_status control_write(void *owner, lib_u32 address, lib_uptr source, lib_uptr bytes)
{
    lib_u32 value = 0;
    lib_memory_copy(&value, lib_uptr_to_pointer(source), bytes);
    if (!(address & 4095u) && bytes == 4u) set_mode(owner, value);
    return LIB_STATUS_OK;
}

static lib_status port_read(void *owner, lib_u16 port, lib_u64 tick, lib_u32 *value)
{
    (void)tick;
    (void)port;
    *value = ((runos_surface *)owner)->mode;
    return LIB_STATUS_OK;
}

static lib_status port_write(void *owner, lib_u16 port, lib_u8 bytes, lib_u32 value)
{
    if (!(port & 3u) && bytes == 4u) set_mode(owner, value);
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
        .identity = 0x00045255u, .class_revision = 0x03000000u,
        .bars = {
            {.bytes = RUNOS_DISPLAY_BYTES, .owner = display, .prefetch = LIB_TRUE},
            {.bytes = 4u, .owner = &display->chip, .io = LIB_TRUE,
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
    display->chip.mode = 0;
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
    *view = (runos_raster){display->chip.pixels, depth == 8 ? display->chip.palette : LIB_NULL,
        width, (mode >> 12) & 4095u, width, depth};
    return LIB_TRUE;
}
