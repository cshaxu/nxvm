#ifndef VM_PROFILE_PC_AT_CONSTRUCTION_INTERFACE_H
#define VM_PROFILE_PC_AT_CONSTRUCTION_INTERFACE_H

#include "nxvm-machine/runtime/input_interface.h"

lib_status vm_profile_machine_plan_create_default(const nxvm_machine_runtime_config *config,
    const nxvm_machine_runtime_assets *assets, nxvm_machine_runtime_construction *out_construction);

#endif
