#include "display_interface.h"
#include "resources_interface.h"

/* BAR0 is always pixel storage. BAR1 holds a read-only signature and
 * the mode selector and a coherent RAM capability. Control accesses
 * never alias a pixel page. */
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
    return (lib_u8 *)display->pixels + (address & (RUNOS_DISPLAY_BYTES - 1u));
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
    return bytes == 4u && !(address & 3u) ? LIB_STATUS_OK : LIB_STATUS_UNSUPPORTED;
}

static lib_status control_read(void *owner, lib_u32 address, lib_uptr dest,
    lib_uptr bytes, lib_bool observe)
{
    (void)observe;
    const lib_u32 offset = address & 4095u;
    lib_u32 value = 0;
    switch (offset) {
    case 0u: value = 0x31534f52u; break;
    case 4u: value = *(lib_u32 *)owner; break;
    case 8u: value = 1u; break; /* BAR0 is coherent RAM on an identity PCI bus. */
    }
    lib_memory_copy(lib_uptr_to_pointer(dest), &value, bytes);
    return LIB_STATUS_OK;
}

static lib_status control_write(void *owner, lib_u32 address, lib_uptr source, lib_uptr bytes)
{
    if ((address & 4095u) == 4u) {
        lib_u32 mode;
        lib_memory_copy(&mode, lib_uptr_to_pointer(source), bytes);
        if (mode <= 1u) *(lib_u32 *)owner = mode;
    }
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
    display->pixels = pixels;
    display->pci = (runos_pci_function){
        .identity = 0x00045255u, .class_revision = 0x03800001u,
        .bars = {
            {.bytes = RUNOS_DISPLAY_BYTES, .owner = display, .prefetch = LIB_TRUE},
            {.bytes = 4096u, .owner = &display->mode}
        }
    };
    const x86_core_machine_memory_device_callbacks memory = {pixels_read, pixels_write, pixels_query};
    const x86_core_machine_memory_device_callbacks registers = {control_read, control_write, control_query};
    lib_status status = install_bar(core, &display->pci.bars[0], memory,
        X86_CORE_MACHINE_MEMORY_PROVIDER_CPU_RAM_OVERLAY);
    if (status != LIB_STATUS_OK) return status;
    status = x86_core_machine_set_memory_read_span(core, display, pixel_span);
    if (status != LIB_STATUS_OK) return status;
    status = install_bar(core, &display->pci.bars[1], registers,
        X86_CORE_MACHINE_MEMORY_PROVIDER_OVERLAY);
    if (status == LIB_STATUS_OK) bus->slots[3] = &display->pci;
    return status;
}

lib_bool runos_display_active(const runos_display *display)
{
    return display->mode == 1u && display->pci.bars[0].enabled && display->pci.bars[1].enabled;
}
