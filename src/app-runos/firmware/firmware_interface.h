#ifndef APP_RUNOS_FIRMWARE_FIRMWARE_INTERFACE_H
#define APP_RUNOS_FIRMWARE_FIRMWARE_INTERFACE_H
#include "../board/boot_order_interface.h"
#include "x86-core-base/machine/machine_interface.h"

typedef struct app_runos_firmware_acpi_config {
    lib_u32 pci_first;
    lib_bool kit, com1, lpt1;
} app_runos_firmware_acpi_config;

lib_status app_runos_firmware_prepare(const lib_u8 **font);
lib_status app_runos_firmware_install(x86_core_base_machine_context *core, lib_bool trace,
    const app_runos_firmware_acpi_config *acpi,
    const app_runos_board_boot_targets *targets);
lib_status app_runos_firmware_report(x86_core_base_machine_context *core, lib_u64 ticks);

#endif
