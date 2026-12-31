#include "app-5170/machine_construction_interface.h"
#include "app-5170/machine_config_interface.h"
#include "ibmpc-machine/runtime/pc_at_preparation_interface.h"
#include "ibmpc-machine/runtime/preparation_interface.h"

static lib_status app_5170_prepare_5170(const ibmpc_machine_runtime_config *config,
    ibmpc_hardware_board_base_pc_at_plan_snapshot *profile,
    ibmpc_machine_runtime_construction *construction)
{
    if (ibmpc_machine_runtime_floppy_select(config, IBMPC_HARDWARE_BOARD_BASE_FLOPPY_525_1200K,
            (1u << IBMPC_HARDWARE_BOARD_BASE_FLOPPY_525_1200K) | (1u << IBMPC_HARDWARE_BOARD_BASE_FLOPPY_525_360K),
            &construction->media_kind) != LIB_STATUS_OK ||
        app_5170_plan_create_memory(config->memory_bytes,
            profile) != LIB_STATUS_OK) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    construction->floppy_kind = IBMPC_HARDWARE_BOARD_BASE_FLOPPY_525_1200K;
    return LIB_STATUS_OK;
}

lib_status app_5170_machine_plan_create_5170(const ibmpc_machine_runtime_config *config,
    const ibmpc_machine_runtime_assets *assets, ibmpc_machine_runtime_construction *out_construction)
{
    return ibmpc_machine_runtime_pc_at_construction_create(config, assets, app_5170_prepare_5170,
        out_construction);
}
