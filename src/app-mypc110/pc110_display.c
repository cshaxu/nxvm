/* Copyright 2012-2026 Neko. */
#include "app-mypc110/pc110_display_interface.h"

static lib_status app_mypc110_display_port_read(void *owner, lib_u16 port,
    lib_u64 tick, lib_u32 *out_value)
{
    lib_u8 value;
    lib_status status;

    (void)tick;
    if (out_value == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    status = nxvm_hardware_chips_ct_vga_vga_read(owner, port, &value);
    if (status == LIB_STATUS_OK) *out_value = value;
    return status;
}

static lib_status app_mypc110_display_port_write(void *owner, lib_u16 port,
    lib_u8 access_bytes, lib_u32 value)
{
    (void)access_bytes;
    if (value > 0xffu) return LIB_STATUS_INVALID_ARGUMENT;
    return nxvm_hardware_chips_ct_vga_vga_write(owner, port, (lib_u8)value);
}

static lib_status app_mypc110_display_memory_query(void *owner, lib_u32 physical,
    lib_uptr bytes, x86_core_base_machine_memory_access access)
{
    return nxvm_hardware_chips_ct_vga_memory_query(owner, physical, bytes,
        access == X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE ? LIB_TRUE : LIB_FALSE);
}

static lib_status app_mypc110_display_memory_read(void *owner, lib_u32 physical,
    lib_uptr destination, lib_uptr bytes, lib_bool observe_only)
{
    if (owner == LIB_NULL || destination == 0u || bytes == 0u) {
        return LIB_STATUS_UNSUPPORTED;
    }
    return nxvm_hardware_chips_ct_vga_memory_read(owner, physical, (void *)destination, bytes,
        observe_only);
}

static lib_status app_mypc110_display_memory_write(void *owner, lib_u32 physical,
    lib_uptr source, lib_uptr bytes)
{
    if (owner == LIB_NULL || source == 0u || bytes == 0u) {
        return LIB_STATUS_UNSUPPORTED;
    }
    return nxvm_hardware_chips_ct_vga_memory_write(owner, physical, (const void *)source, bytes);
}

lib_status app_mypc110_display_install_routes(x86_core_base_machine_context *machine,
    nxvm_hardware_chips_ct_vga_device *controller)
{
    const x86_core_base_machine_port_route ports[] = {
        {0x03c0u, app_mypc110_display_port_read,
            app_mypc110_display_port_write, controller, LIB_FALSE, 0u},
        {0x03c1u, app_mypc110_display_port_read,
            app_mypc110_display_port_write, controller, LIB_FALSE, 0u},
        {0x03c2u, app_mypc110_display_port_read,
            app_mypc110_display_port_write, controller, LIB_FALSE, 0u},
        {0x03c4u, app_mypc110_display_port_read,
            app_mypc110_display_port_write, controller, LIB_FALSE, 0x03c6u},
        {0x03c5u, app_mypc110_display_port_read,
            app_mypc110_display_port_write, controller, LIB_FALSE, 0u},
        {0x03c6u, app_mypc110_display_port_read,
            app_mypc110_display_port_write, controller, LIB_FALSE, 0u},
        {0x03c7u, app_mypc110_display_port_read,
            app_mypc110_display_port_write, controller, LIB_FALSE, 0u},
        {0x03c8u, app_mypc110_display_port_read,
            app_mypc110_display_port_write, controller, LIB_FALSE, 0u},
        {0x03c9u, app_mypc110_display_port_read,
            app_mypc110_display_port_write, controller, LIB_FALSE, 0u},
        {0x03ccu, app_mypc110_display_port_read,
            app_mypc110_display_port_write, controller, LIB_FALSE, 0u},
        {0x03ceu, app_mypc110_display_port_read,
            app_mypc110_display_port_write, controller, LIB_FALSE, 0x03d0u},
        {0x03cfu, app_mypc110_display_port_read,
            app_mypc110_display_port_write, controller, LIB_FALSE, 0u},
        {0x03d4u, app_mypc110_display_port_read,
            app_mypc110_display_port_write, controller, LIB_FALSE, 0x03d6u},
        {0x03d5u, app_mypc110_display_port_read,
            app_mypc110_display_port_write, controller, LIB_FALSE, 0u},
        {NXVM_HARDWARE_CHIPS_CT_VGA_EXTENSION_INDEX_PORT, app_mypc110_display_port_read,
            app_mypc110_display_port_write, controller, LIB_FALSE,
            NXVM_HARDWARE_CHIPS_CT_VGA_EXTENSION_DATA_PORT + 1u},
        {NXVM_HARDWARE_CHIPS_CT_VGA_EXTENSION_DATA_PORT, app_mypc110_display_port_read,
            app_mypc110_display_port_write, controller, LIB_FALSE, 0u},
        {0x03dau, app_mypc110_display_port_read,
            app_mypc110_display_port_write, controller, LIB_FALSE, 0u}
    };
    const x86_core_base_machine_memory_device_route memory = {
        APP_MYPC110_DISPLAY_MEMORY_START, APP_MYPC110_DISPLAY_MEMORY_BYTES,
        {app_mypc110_display_memory_read, app_mypc110_display_memory_write,
            app_mypc110_display_memory_query},
        X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_STANDARD, LIB_NULL
    };
    lib_status status;

    if (machine == LIB_NULL || controller == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    status = x86_core_base_machine_install_port_routes(machine, ports,
        sizeof(ports) / sizeof(ports[0]));
    if (status != LIB_STATUS_OK) return status;
    status = x86_core_base_machine_install_memory_device_routes(machine, &memory, 1u,
        LIB_NULL, LIB_NULL, controller);
    if (status != LIB_STATUS_OK)
        (void)x86_core_base_machine_remove_port_routes(machine, controller);
    return status;
}
