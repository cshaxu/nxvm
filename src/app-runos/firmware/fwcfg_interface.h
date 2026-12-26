#ifndef APP_RUNOS_FIRMWARE_FWCFG_INTERFACE_H
#define APP_RUNOS_FIRMWARE_FWCFG_INTERFACE_H

#include "x86-core-base/machine/port_interface.h"

/* The one RunOS instance borrows the pinned VGA image through teardown. */
lib_status app_runos_firmware_fwcfg_add_file(const char *name, const lib_u8 *data, lib_u32 size);
struct app_runos_firmware_acpi_config;
lib_u32 app_runos_firmware_acpi_dsdt(lib_u8 *data, lib_size capacity,
    const struct app_runos_firmware_acpi_config *config);
lib_status app_runos_firmware_acpi_install(const struct app_runos_firmware_acpi_config *config);
lib_status app_runos_firmware_fwcfg_install(x86_core_base_machine_context *machine);
void app_runos_firmware_fwcfg_reset(void);
lib_u32 app_runos_firmware_fwcfg_vga_bytes(void);

#endif
