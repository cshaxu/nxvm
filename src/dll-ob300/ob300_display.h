#ifndef DLL_OB300_DISPLAY_H
#define DLL_OB300_DISPLAY_H

#include "x86-core-base/machine/machine_interface.h"
#include "ibmpc-hardware/chips/ct-vga/ct_vga_interface.h"

lib_status dll_ob300_display_install(x86_core_base_machine_context *core, ibmpc_hardware_chips_ct_vga_device *chip);

#endif
