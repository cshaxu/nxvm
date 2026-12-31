/* Copyright 2012-2026 Neko. */
#ifndef APP_PC110_DISPLAY_INTERFACE_H
#define APP_PC110_DISPLAY_INTERFACE_H

#include "x86-core-base/machine/machine_interface.h"
#include "ibmpc-hardware/chips/ct-vga/ct_vga_interface.h"

#define APP_PC110_DISPLAY_MEMORY_START 0x000a0000u
#define APP_PC110_DISPLAY_MEMORY_BYTES 0x00020000u

/* Installs only the sourced CT_VGA extension ports and the normal VGA
 * A0000h-BFFFFh CPU aperture. It is not a panel or VGA scanout contract. */
lib_status app_pc110_display_install_routes(x86_core_base_machine_context *machine,
    ibmpc_hardware_chips_ct_vga_device *controller);

#endif
