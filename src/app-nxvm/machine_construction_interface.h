#ifndef APP_NXVM_PC_AT_CONSTRUCTION_INTERFACE_H
#define APP_NXVM_PC_AT_CONSTRUCTION_INTERFACE_H

#include "nxvm-machine/runtime/input_interface.h"

lib_status app_nxvm_machine_plan_create_default(const nxvm_machine_runtime_config *config,
    const nxvm_machine_runtime_assets *assets, nxvm_machine_runtime_construction *out_construction);

#endif
