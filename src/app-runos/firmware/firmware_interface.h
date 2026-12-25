#ifndef RUNOS_FIRMWARE_H
#define RUNOS_FIRMWARE_H
#include "../board/boot_order_interface.h"
#include "x86-core-base/machine/machine_interface.h"

lib_status runos_firmware_install(x86_core_base_machine_context *core, lib_bool trace, lib_bool acpi, lib_bool kit,
    const runos_boot_targets *targets);
lib_status runos_firmware_report(x86_core_base_machine_context *core, lib_u64 ticks);

const lib_u8 *runos_vga_font16(void);

#endif
