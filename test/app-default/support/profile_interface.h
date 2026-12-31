#ifndef APP_DEFAULT_TEST_SUPPORT_PROFILE_H
#define APP_DEFAULT_TEST_SUPPORT_PROFILE_H

#include "app-default/machine_construction_interface.h"
#include "ibmpc-machine/runtime/machine_interface.h"

static inline lib_status app_default_test_support_machine_create_from_assets(
    const ibmpc_machine_runtime_config *config, const ibmpc_machine_runtime_assets *assets, ibmpc_machine_runtime_instance **out_machine)
{
    ibmpc_machine_runtime_construction construction;
    lib_status status;

    if (out_machine == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    *out_machine = LIB_NULL;
    status = app_default_machine_plan_create_default(config, assets, &construction);
    if (status != LIB_STATUS_OK) return status;
    return ibmpc_machine_runtime_create(config, &construction, out_machine);
}

#endif
