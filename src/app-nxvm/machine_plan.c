#include "app-nxvm/machine_construction_interface.h"
#include "app-nxvm/machine_config_interface.h"
#include "nxvm-machine/runtime/pc_at_preparation_interface.h"
#include "nxvm-machine/runtime/preparation_interface.h"

static lib_status vm_profile_prepare_default(const nxvm_machine_runtime_config *config,
    nxvm_hardware_board_base_pc_at_plan_snapshot *profile,
    nxvm_machine_runtime_construction *construction)
{
    vm_profile_default_at_request request = {0};

    if (nxvm_machine_runtime_floppy_select(config, NXVM_HARDWARE_BOARD_BASE_FLOPPY_35_1440K,
            (1u << NXVM_HARDWARE_BOARD_BASE_FLOPPY_35_1440K) | (1u << NXVM_HARDWARE_BOARD_BASE_FLOPPY_35_720K) |
            (1u << NXVM_HARDWARE_BOARD_BASE_FLOPPY_525_1200K) | (1u << NXVM_HARDWARE_BOARD_BASE_FLOPPY_525_360K),
            &construction->media_kind) != LIB_STATUS_OK) return LIB_STATUS_INVALID_ARGUMENT;
    if (config->cpu_profile != X86_CORE_BASE_CPU_PROFILE_DEFAULT ||
        config->fpu_profile != X86_CORE_BASE_FPU_PROFILE_NONE) {
        request.requested_options |= VM_PROFILE_DEFAULT_AT_SESSION_OPTION_CPU_FPU;
        request.cpu_profile = config->cpu_profile;
        request.fpu_profile = config->fpu_profile;
    }
    if (config->memory_bytes != 0u) {
        request.requested_options |= VM_PROFILE_DEFAULT_AT_SESSION_OPTION_MEMORY;
        request.memory_bytes = config->memory_bytes;
    }
    if (construction->media_kind != NXVM_HARDWARE_BOARD_BASE_FLOPPY_35_1440K) {
        request.requested_options |= VM_PROFILE_DEFAULT_AT_SESSION_OPTION_FLOPPY;
        request.floppy_cmos_type = nxvm_hardware_board_base_floppy_cmos_type_get(construction->media_kind);
    }
    if (vm_profile_default_at_plan_create(&request, profile) != LIB_STATUS_OK) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    construction->floppy_kind = construction->media_kind;
    return LIB_STATUS_OK;
}

lib_status vm_profile_machine_plan_create_default(const nxvm_machine_runtime_config *config,
    const nxvm_machine_runtime_assets *assets, nxvm_machine_runtime_construction *out_construction)
{
    return nxvm_machine_runtime_pc_at_construction_create(config, assets, vm_profile_prepare_default,
        out_construction);
}
