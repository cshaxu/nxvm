#ifndef APP_PC110_CONFIG_INTERFACE_H
#define APP_PC110_CONFIG_INTERFACE_H

#include "lib/types/scalar_interface.h"
#include "ibmpc-hardware/chips/vl82c420/vl82c420_interface.h"
#include "x86-core-base/machine/port_interface.h"

typedef struct app_pc110_firmware app_pc110_firmware;

lib_status app_pc110_config_initialize_cold_image(ibmpc_hardware_chips_vl82c420_device *chip);
/* Install after this firmware's memory routes, on the same Core. A failed
 * installation leaves the borrowed configuration chip unchanged. */
lib_status app_pc110_config_install_routes(x86_core_base_machine_context *machine,
    app_pc110_firmware *firmware, ibmpc_hardware_chips_vl82c420_device *chip);

#endif
