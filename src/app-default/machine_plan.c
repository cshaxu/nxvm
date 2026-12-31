#include "app-default/machine_construction_interface.h"
#include "app-default/machine_config_interface.h"
#include "ibmpc-machine/runtime/pc_at_preparation_interface.h"
#include "ibmpc-machine/runtime/preparation_interface.h"

static lib_status app_default_prepare_default(const ibmpc_machine_runtime_config *config,
    ibmpc_hardware_board_base_pc_at_plan_snapshot *profile,
    ibmpc_machine_runtime_construction *construction)
{
    app_default_default_at_request request = {0};

    if (ibmpc_machine_runtime_floppy_select(config, IBMPC_HARDWARE_BOARD_BASE_FLOPPY_35_1440K,
            (1u << IBMPC_HARDWARE_BOARD_BASE_FLOPPY_35_1440K) | (1u << IBMPC_HARDWARE_BOARD_BASE_FLOPPY_35_720K) |
            (1u << IBMPC_HARDWARE_BOARD_BASE_FLOPPY_525_1200K) | (1u << IBMPC_HARDWARE_BOARD_BASE_FLOPPY_525_360K),
            &construction->media_kind) != LIB_STATUS_OK) return LIB_STATUS_INVALID_ARGUMENT;
    if (config->cpu_profile != X86_CORE_BASE_CPU_PROFILE_DEFAULT ||
        config->fpu_profile != X86_CORE_BASE_FPU_PROFILE_NONE) {
        request.requested_options |= APP_DEFAULT_DEFAULT_AT_SESSION_OPTION_CPU_FPU;
        request.cpu_profile = config->cpu_profile;
        request.fpu_profile = config->fpu_profile;
    }
    if (config->memory_bytes != 0u) {
        request.requested_options |= APP_DEFAULT_DEFAULT_AT_SESSION_OPTION_MEMORY;
        request.memory_bytes = config->memory_bytes;
    }
    if (construction->media_kind != IBMPC_HARDWARE_BOARD_BASE_FLOPPY_35_1440K) {
        request.requested_options |= APP_DEFAULT_DEFAULT_AT_SESSION_OPTION_FLOPPY;
        request.floppy_cmos_type = ibmpc_hardware_board_base_floppy_cmos_type_get(construction->media_kind);
    }
    if (app_default_default_at_plan_create(&request, profile) != LIB_STATUS_OK) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    construction->floppy_kind = construction->media_kind;
    return LIB_STATUS_OK;
}

lib_status app_default_machine_plan_create_default(const ibmpc_machine_runtime_config *config,
    const ibmpc_machine_runtime_assets *assets, ibmpc_machine_runtime_construction *out_construction)
{
    return ibmpc_machine_runtime_pc_at_construction_create(config, assets, app_default_prepare_default,
        out_construction);
}
