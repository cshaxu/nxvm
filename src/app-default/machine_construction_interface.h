#ifndef APP_DEFAULT_PC_AT_CONSTRUCTION_INTERFACE_H
#define APP_DEFAULT_PC_AT_CONSTRUCTION_INTERFACE_H

#include "ibmpc-machine/runtime/input_interface.h"

lib_status app_default_machine_plan_create_default(const ibmpc_machine_runtime_config *config,
    const ibmpc_machine_runtime_assets *assets, ibmpc_machine_runtime_construction *out_construction);

#endif
