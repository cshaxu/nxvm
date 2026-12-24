#include "app-my5170/machine_construction_interface.h"
#include "app-my5170/machine_config_interface.h"
#include "nxvm-machine/runtime/pc_at_preparation_interface.h"
#include "nxvm-machine/runtime/preparation_interface.h"

static lib_status vm_profile_prepare_5170(const nxvm_machine_runtime_config *config,
    nxvm_hardware_board_base_pc_at_plan_snapshot *profile,
    nxvm_machine_runtime_construction *construction)
{
    if (nxvm_machine_runtime_floppy_select(config, NXVM_HARDWARE_BOARD_BASE_FLOPPY_525_1200K,
            (1u << NXVM_HARDWARE_BOARD_BASE_FLOPPY_525_1200K) | (1u << NXVM_HARDWARE_BOARD_BASE_FLOPPY_525_360K),
            &construction->media_kind) != LIB_STATUS_OK ||
        vm_profile_ibm_5170_plan_create_memory(config->memory_bytes,
            profile) != LIB_STATUS_OK) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    construction->floppy_kind = NXVM_HARDWARE_BOARD_BASE_FLOPPY_525_1200K;
    return LIB_STATUS_OK;
}

lib_status vm_profile_machine_plan_create_5170(const nxvm_machine_runtime_config *config,
    const nxvm_machine_runtime_assets *assets, nxvm_machine_runtime_construction *out_construction)
{
    return nxvm_machine_runtime_pc_at_construction_create(config, assets, vm_profile_prepare_5170,
        out_construction);
}
