#include "lib/types/memory_interface.h"
#include "ibmpc-machine/runtime/pc_at_preparation_interface.h"
#include "ibmpc-machine/runtime/preparation_interface.h"
#include "ibmpc-hardware/board-base/at_assembly_interface.h"
#include "ibmpc-hardware/board-base/pc_at_rom_interface.h"

#include "ibmpc-machine/media/media_interface.h"

typedef struct ibmpc_machine_runtime_pc_at_machine_plan {
    ibmpc_machine_runtime_construction construction;
    ibmpc_hardware_board_base_pc_at_plan_snapshot profile;
    struct {
        lib_u8 image[IBMPC_HARDWARE_BOARD_BASE_EXTERNAL_PC_AT_ROM_BYTES];
        lib_u8 video[IBMPC_HARDWARE_BOARD_BASE_EXTERNAL_PC_AT_VIDEO_ROM_MAX_BYTES];
        lib_size video_bytes;
        ibmpc_hardware_board_base_external_pc_at_rom_context context;
    } firmware;
} ibmpc_machine_runtime_pc_at_machine_plan;

static lib_status ibmpc_machine_runtime_plan_pc_at_rom(ibmpc_machine_runtime_pc_at_machine_plan *plan,
    const ibmpc_machine_runtime_config *config, const ibmpc_machine_runtime_assets *assets)
{
    if (config->bios_count == 0u || config->bios_count > 2u) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    if (config->bios_count == 1u) {
        if (ibmpc_machine_runtime_asset_copy(plan->firmware.image,
                IBMPC_HARDWARE_BOARD_BASE_EXTERNAL_PC_AT_ROM_BYTES, assets->bios[0u]) != LIB_STATUS_OK) {
            return LIB_STATUS_INVALID_ARGUMENT;
        }
    } else {
        if (ibmpc_hardware_board_base_rom_interleave(plan->firmware.image, sizeof(plan->firmware.image),
            assets->bios[0u].data, assets->bios[0u].bytes,
            assets->bios[1u].data, assets->bios[1u].bytes) != LIB_STATUS_OK) {
            return LIB_STATUS_INVALID_ARGUMENT;
        }
    }
    if (assets->video.data != LIB_NULL) {
        if (assets->video.bytes == 0u || assets->video.bytes >
            IBMPC_HARDWARE_BOARD_BASE_EXTERNAL_PC_AT_VIDEO_ROM_MAX_BYTES) return LIB_STATUS_INVALID_ARGUMENT;
        if (ibmpc_machine_runtime_asset_copy(plan->firmware.video, assets->video.bytes,
            assets->video) != LIB_STATUS_OK) return LIB_STATUS_INVALID_ARGUMENT;
        plan->firmware.video_bytes = assets->video.bytes;
    } else if (assets->video.bytes != 0u) return LIB_STATUS_INVALID_ARGUMENT;
    plan->firmware.context = (ibmpc_hardware_board_base_external_pc_at_rom_context) {
        plan->firmware.image,
        plan->firmware.video_bytes == 0u ? LIB_NULL : plan->firmware.video,
        plan->firmware.video_bytes};
    plan->construction.firmware_provider = ibmpc_hardware_board_base_external_pc_at_rom_provider();
    plan->construction.firmware_context = &plan->firmware.context;
    return LIB_STATUS_OK;
}

static lib_status ibmpc_machine_runtime_pc_at_configure(void *context, ibmpc_hardware_board_base_plan *core_plan)
{
    const ibmpc_machine_runtime_pc_at_machine_plan *plan = context;
    const ibmpc_hardware_board_base_pc_at_descriptor *profile;
    ibmpc_hardware_board_base_fdc_drive_bindings drives = {
        {IBMPC_MACHINE_MEDIA_FDD_ID, IBMPC_HARDWARE_BOARD_BASE_MEDIA_ID_INVALID,
            IBMPC_HARDWARE_BOARD_BASE_MEDIA_ID_INVALID, IBMPC_HARDWARE_BOARD_BASE_MEDIA_ID_INVALID}, 0x01u, 0x01u,
        {0u, 0u, 0u, 0u}, 0u, {0}
    };
    ibmpc_hardware_board_base_fdc_config fdc = {0};

    if (plan == LIB_NULL || core_plan == LIB_NULL) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    profile = &plan->profile.descriptor;
    if (!ibmpc_hardware_board_base_pc_at_descriptor_is_valid(profile)) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    if (ibmpc_hardware_board_base_at_fdc_materialize(profile->port_leaves, profile->port_leaf_count,
            profile->routes, profile->route_count, &fdc) != LIB_STATUS_OK)
        return LIB_STATUS_INVALID_ARGUMENT;
    fdc.ready_mask = profile->fdc_ready_mask;
    fdc.clock_ticks_per_second = plan->construction.core_config.time_axis.ticks_per_second;
    drives.installed_mask = profile->fdc_installed_mask;
    drives.double_sided_mask = profile->fdc_double_sided_mask;
    lib_memory_copy(drives.cylinder_count, profile->fdc_cylinder_count,
        sizeof(drives.cylinder_count));
    drives.track_zero_active_low_mask = profile->fdc_track_zero_active_low_mask;
    for (ibmpc_hardware_board_base_floppy_kind kind = IBMPC_HARDWARE_BOARD_BASE_FLOPPY_35_1440K;
            kind <= IBMPC_HARDWARE_BOARD_BASE_FLOPPY_35_720K; ++kind) {
        if (ibmpc_hardware_board_base_floppy_cmos_type_get(kind) == profile->cmos.floppy_type) {
            drives.channel = ibmpc_hardware_board_base_floppy_channel_get(kind);
            break;
        }
    }
    if (drives.channel.sample == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    fdc.diagnostic_port = profile->fdc_diagnostic_port;
    fdc.diagnostic_read_value = profile->fdc_diagnostic_read_value;
    if (ibmpc_hardware_board_base_plan_configure_fdc(core_plan, &drives, &fdc) != LIB_STATUS_OK) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    if (!profile->hdc_present) return LIB_STATUS_OK;
    return ibmpc_hardware_board_base_plan_configure_hdc(core_plan, IBMPC_MACHINE_MEDIA_HDD_ID,
        IBMPC_HARDWARE_BOARD_BASE_MEDIA_ID_INVALID, &profile->hdc);
}

lib_status ibmpc_machine_runtime_pc_at_construction_create(const ibmpc_machine_runtime_config *config,
    const ibmpc_machine_runtime_assets *assets, ibmpc_machine_runtime_pc_at_profile_prepare prepare,
    ibmpc_machine_runtime_construction *out_construction)
{
    ibmpc_machine_runtime_pc_at_machine_plan *plan;
    lib_status status = ibmpc_machine_runtime_construction_begin(config, assets, out_construction);

    if (status != LIB_STATUS_OK) return status;
    if (prepare == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    plan = (ibmpc_machine_runtime_pc_at_machine_plan *)lib_allocate_zero(1u, sizeof(*plan));
    if (plan == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    plan->construction.profile = (ibmpc_machine_runtime_profile_binding) {
        .context = plan,
        .configure = ibmpc_machine_runtime_pc_at_configure,
        .release = lib_release};
    status = prepare(config, &plan->profile, &plan->construction);
    if (status == LIB_STATUS_OK) {
        plan->construction.core_config = plan->profile.values.core.configuration;
        plan->construction.timing_rules = plan->profile.values.core.controller_timing_rules;
        plan->construction.topology = plan->profile.topology;
        plan->construction.floppy_slot_count = 1u;
        plan->construction.fixed_disk_slot_count = plan->profile.descriptor.hdc_present ? 1u : 0u;
        plan->construction.hdc_present = plan->profile.descriptor.hdc_present;
        plan->construction.memory_reconfigurable = LIB_TRUE;
        status = ibmpc_machine_runtime_plan_pc_at_rom(plan, config, assets);
    }
    return ibmpc_machine_runtime_construction_finish(&plan->construction, config, assets, status, out_construction);
}
