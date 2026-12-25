#ifndef APP_MYOB300_DISPLAY_H
#define APP_MYOB300_DISPLAY_H

#include "x86-core-base/machine/machine_interface.h"
#include "nxvm-hardware/chips/ct-vga/ct_vga_interface.h"

lib_status app_myob300_display_install(x86_core_base_machine_context *core, nxvm_hardware_chips_ct_vga_device *chip);

#endif
