#include "nxvm-machine/runtime/preparation_interface.h"
#include "app-my5160/machine_construction_interface.h"
#include "app-my5160/machine_config.h"

lib_status vm_profile_machine_plan_create_xt(const nxvm_machine_runtime_config *config,
    const nxvm_machine_runtime_assets *assets, nxvm_machine_runtime_construction *out_construction)
{
    nxvm_machine_runtime_construction candidate = {0};
    vm_profile_xt_5160_268_plan_snapshot profile;
    lib_status status = nxvm_machine_runtime_construction_begin(config, assets, out_construction);

    if (status != LIB_STATUS_OK) return status;
    if (config->bios_count == 0u || config->bios_count > 2u ||
        assets->cmos_seed.data != LIB_NULL || assets->cmos_seed.bytes != 0u ||
        config->memory_bytes != 0u || config->create_fdd ||
        config->create_hdd_cylinders != 0u ||
        config->cpu_profile != X86_CORE_BASE_CPU_PROFILE_DEFAULT ||
        config->fpu_profile != X86_CORE_BASE_FPU_PROFILE_NONE)
        return LIB_STATUS_INVALID_ARGUMENT;
    status = nxvm_machine_runtime_floppy_select(config, NXVM_HARDWARE_BOARD_BASE_FLOPPY_525_360K,
        1u << NXVM_HARDWARE_BOARD_BASE_FLOPPY_525_360K, &candidate.media_kind);
    if (status != LIB_STATUS_OK) return status;
    const lib_bool with_xebec = config->bios_count == 2u && assets->bios[1].data != LIB_NULL;
    status = vm_profile_xt_5160_268_plan_create(&profile, with_xebec);
    if (status != LIB_STATUS_OK) return status;
    candidate.core_config = profile.values.core.configuration;
    candidate.timing_rules = profile.values.core.controller_timing_rules;
    candidate.topology = profile.topology;
    candidate.floppy_kind = NXVM_HARDWARE_BOARD_BASE_FLOPPY_525_360K;
    candidate.floppy_slot_count = 1u;
    candidate.fixed_disk_slot_count = with_xebec ? 1u : 0u;
    candidate.hdc_present = with_xebec;
    status = my5160_firmware_prepare(assets, config->bios_count, &candidate);
    return nxvm_machine_runtime_construction_finish(&candidate, config, assets, status,
        out_construction);
}
