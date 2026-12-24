#ifndef VM_PROFILE_XT_CONSTRUCTION_INTERFACE_H
#define VM_PROFILE_XT_CONSTRUCTION_INTERFACE_H

#include "nxvm-machine/runtime/input_interface.h"

lib_status vm_profile_machine_plan_create_xt(const nxvm_machine_runtime_config *config,
    const nxvm_machine_runtime_assets *assets, nxvm_machine_runtime_construction *out_construction);

#endif
