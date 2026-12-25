#ifndef MYPC110_CONFIG_INTERFACE_H
#define MYPC110_CONFIG_INTERFACE_H

#include "lib/types/scalar_interface.h"
#include "nxvm-hardware/chips/vl82c420/vl82c420_interface.h"
#include "x86-core-base/machine/port_interface.h"

typedef struct mypc110_firmware mypc110_firmware;

lib_status mypc110_config_initialize_cold_image(nxvm_hardware_chips_vl82c420_device *chip);
/* Install after this firmware's memory routes, on the same Core. A failed
 * installation leaves the borrowed configuration chip unchanged. */
lib_status mypc110_config_install_routes(x86_core_base_machine_context *machine,
    mypc110_firmware *firmware, nxvm_hardware_chips_vl82c420_device *chip);

#endif
