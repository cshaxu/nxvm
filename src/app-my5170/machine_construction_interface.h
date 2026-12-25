#ifndef APP_MY5170_CONSTRUCTION_INTERFACE_H
#define APP_MY5170_CONSTRUCTION_INTERFACE_H

#include "nxvm-machine/runtime/input_interface.h"

lib_status app_my5170_machine_plan_create_5170(const nxvm_machine_runtime_config *config,
    const nxvm_machine_runtime_assets *assets, nxvm_machine_runtime_construction *out_construction);

#endif
