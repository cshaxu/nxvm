#ifndef MY5170_CONSTRUCTION_INTERFACE_H
#define MY5170_CONSTRUCTION_INTERFACE_H

#include "nxvm-machine/runtime/input_interface.h"

lib_status vm_profile_machine_plan_create_5170(const nxvm_machine_config *config,
    const nxvm_machine_assets *assets, nxvm_machine_construction *out_construction);

#endif
