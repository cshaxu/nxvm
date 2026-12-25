#ifndef APP_MY5160_XT_CONSTRUCTION_INTERFACE_H
#define APP_MY5160_XT_CONSTRUCTION_INTERFACE_H

#include "nxvm-machine/runtime/input_interface.h"

lib_status app_my5160_machine_plan_create_xt(const nxvm_machine_runtime_config *config,
    const nxvm_machine_runtime_assets *assets, nxvm_machine_runtime_construction *out_construction);

#endif
