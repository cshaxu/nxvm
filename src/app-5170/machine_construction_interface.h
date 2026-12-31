#ifndef APP_5170_CONSTRUCTION_INTERFACE_H
#define APP_5170_CONSTRUCTION_INTERFACE_H

#include "ibmpc-machine/runtime/input_interface.h"

lib_status app_5170_machine_plan_create_5170(const ibmpc_machine_runtime_config *config,
    const ibmpc_machine_runtime_assets *assets, ibmpc_machine_runtime_construction *out_construction);

#endif
