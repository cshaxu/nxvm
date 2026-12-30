#ifndef DLL_5160_XT_CONSTRUCTION_INTERFACE_H
#define DLL_5160_XT_CONSTRUCTION_INTERFACE_H

#include "ibmpc-machine/runtime/input_interface.h"

lib_status dll_5160_machine_plan_create_xt(const ibmpc_machine_runtime_config *config,
    const ibmpc_machine_runtime_assets *assets, ibmpc_machine_runtime_construction *out_construction);

#endif
