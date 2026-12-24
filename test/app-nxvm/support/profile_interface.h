#ifndef TEST_APP_NXVM_PROFILE_H
#define TEST_APP_NXVM_PROFILE_H

#include "app-nxvm/machine_construction_interface.h"
#include "nxvm-machine/runtime/machine_interface.h"

static inline lib_status vm_test_machine_create_from_assets(
    const nxvm_machine_runtime_config *config, const nxvm_machine_runtime_assets *assets, nxvm_machine_runtime_instance **out_machine)
{
    nxvm_machine_runtime_construction construction;
    lib_status status;

    if (out_machine == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    *out_machine = LIB_NULL;
    status = vm_profile_machine_plan_create_default(config, assets, &construction);
    if (status != LIB_STATUS_OK) return status;
    return nxvm_machine_runtime_create(config, &construction, out_machine);
}

#endif
