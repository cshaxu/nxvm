#include "lib/types/memory_interface.h"
#include "dll-nxvm/machine_config_interface.h"

static lib_i32 dll_nxvm_default_descriptor_validate(
    const ibmpc_hardware_board_base_pc_at_descriptor *descriptor);

static const ibmpc_hardware_board_base_pc_at_descriptor dll_nxvm_default_pc_at_descriptor = {
    "default-pc-at",
    1u,
    X86_CORE_BASE_CPU_PROFILE_80386,
    X86_CORE_BASE_FPU_PROFILE_NONE,
    1u,
    { 1u, 0u, 0u, 0u, 0u, 0u },
    { { 0u, 0u, 0u, X86_CORE_BASE_MACHINE_EXTERNAL_CYCLE_OVERLAP_DISABLED, 0u, 0u },
        {{0}}, 0u, LIB_FALSE, LIB_FALSE, LIB_FALSE, 8u },
    { { 1u, 1u, 0u }, { 596591u, 4000000u, 0u }, { 1u, 1u, 0u },
        { 1u, 1u, 0u }, { 1u, 1u, 0u }, { 1u, 1u, 0u },
        { 1u, 1u, 0u } },
    { X86_CORE_BASE_MACHINE_TIME_AXIS_UNQUALIFIED, 0u },
    { IBMPC_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_L2_FALLBACK,
        IBMPC_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_L2_FALLBACK,
        IBMPC_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_L2_FALLBACK,
        IBMPC_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_L2_FALLBACK,
        IBMPC_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_L2_FALLBACK },
    {{0u}},
    0u,
    0u,
    0u,
    0u,
    LIB_FALSE,
    0u,
    LIB_FALSE,
    0u,
    50000u,
    { 48u, 8u, 8u },
    { IBMPC_HARDWARE_BOARD_BASE_VADP_EGA_APERTURE_BASE, IBMPC_HARDWARE_BOARD_BASE_VADP_EGA_APERTURE_BYTES,
        0x03u, 0x00u, 0x0fu, 0x02u, LIB_TRUE },
    { { 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x04u, 0x00u, 0xffu },
        { 0x00u, 0x01u, 0x02u, 0x03u, 0x04u, 0x05u, 0x06u, 0x07u,
            0x08u, 0x09u, 0x0au, 0x0bu, 0x0cu, 0x0du, 0x0eu, 0x0fu,
            0x00u, 0x00u, 0x0fu, 0x00u, 0x00u } },
    16u * 1024u * 1024u,
    LIB_TRUE,
    0x9fc0u,
    0x0fu,
    LIB_TRUE,
    LIB_FALSE,
    IBMPC_HARDWARE_BOARD_AT_PLANAR_PARITY_REFRESH_STATUS_PIT_COUNTER_1,
    0u,
    LIB_TRUE,
    LIB_FALSE,
    LIB_FALSE,
    IBMPC_HARDWARE_BOARD_BASE_PC_AT_FIRMWARE_SLOT_GENERIC,
    LIB_FALSE,
    { 0xfffffff0u, 0x000ffff0u, 16u, 0xf000u, 0xfff0u },
    { 0x21u, 0x027fu, 0x40u, 0xf0u, 0x2fu, 0u, 0x80u },
    ibmpc_hardware_board_at_port_leaves,
    sizeof(ibmpc_hardware_board_at_port_leaves) / sizeof(ibmpc_hardware_board_at_port_leaves[0]),
    ibmpc_hardware_board_at_routes_with_aux,
    sizeof(ibmpc_hardware_board_at_routes_with_aux) / sizeof(ibmpc_hardware_board_at_routes_with_aux[0]),
    { .protocol = IBMPC_HARDWARE_BOARD_BASE_HDC_PROTOCOL_ATA_PIO, .irq = 14u,
        /* 86Box's generic ATA fallback completes through a controller timer,
         * rather than at command issue.  200 is this profile's frozen
         * Other-L2 service quantum in the existing Core elapsed axis; it is
         * not a universal ATA mechanical-time or wall-clock assertion. */
        .service = {200u, 200u},
        .bus.task_file = {
            IBMPC_HARDWARE_BOARD_BASE_HDC_PRIMARY_PORTS,
            .lba28_supported = LIB_TRUE }},
    ibmpc_hardware_board_base_pc_at_firmware_services,
    sizeof(ibmpc_hardware_board_base_pc_at_firmware_services) /
        sizeof(ibmpc_hardware_board_base_pc_at_firmware_services[0]),
    0x01u, 0x01u, {80u, 0u, 0u, 0u}, 0u, 0u, 0u, LIB_FALSE, dll_nxvm_default_descriptor_validate,
    0u /* Uncalibrated service axis: pulse ordering only. */
};

static const lib_u32 dll_nxvm_default_pc_at_contract_ids[] = {1u};

const ibmpc_hardware_board_base_pc_at_descriptor *
dll_nxvm_default_pc_at_descriptor_get(void)
{
    return &dll_nxvm_default_pc_at_descriptor;
}

lib_status dll_nxvm_default_at_plan_create(
    const dll_nxvm_default_at_request *request,
    ibmpc_hardware_board_base_pc_at_plan_snapshot *out_profile)
{
    const ibmpc_hardware_board_base_pc_at_descriptor *descriptor = dll_nxvm_default_pc_at_descriptor_get();
    const lib_u32 allowed = DLL_NXVM_DEFAULT_AT_SESSION_OPTION_CPU_FPU |
        DLL_NXVM_DEFAULT_AT_SESSION_OPTION_MEMORY | DLL_NXVM_DEFAULT_AT_SESSION_OPTION_FLOPPY;
    const ibmpc_hardware_board_base_contract_catalog catalog = { dll_nxvm_default_pc_at_contract_ids,
        sizeof(dll_nxvm_default_pc_at_contract_ids) / sizeof(dll_nxvm_default_pc_at_contract_ids[0]) };
    x86_core_base_cpu_profile cpu = descriptor->cpu_profile;
    x86_core_base_fpu_profile fpu = descriptor->fpu_profile;
    lib_u8 floppy = descriptor->cmos.floppy_type;
    ibmpc_hardware_board_base_contract_values values = {0};
    lib_size bytes = descriptor->default_memory_bytes;

    if (request == LIB_NULL || out_profile == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    lib_memory_set(out_profile, 0, sizeof(*out_profile));
    if ((request->requested_options & ~allowed) != 0u) return LIB_STATUS_INVALID_ARGUMENT;
    if ((request->requested_options & DLL_NXVM_DEFAULT_AT_SESSION_OPTION_CPU_FPU) != 0u) {
        cpu = request->cpu_profile;
        fpu = request->fpu_profile;
    }
    if ((request->requested_options & DLL_NXVM_DEFAULT_AT_SESSION_OPTION_MEMORY) != 0u) {
        bytes = request->memory_bytes;
        if (bytes == 0u) return LIB_STATUS_INVALID_ARGUMENT;
    }
    if ((request->requested_options & DLL_NXVM_DEFAULT_AT_SESSION_OPTION_FLOPPY) != 0u) {
        floppy = request->floppy_cmos_type;
        if (floppy != 0x10u && floppy != 0x20u && floppy != 0x30u && floppy != 0x40u)
            return LIB_STATUS_INVALID_ARGUMENT;
    }
    if (ibmpc_hardware_board_base_pc_at_values_create(descriptor, cpu, fpu, &values) != LIB_STATUS_OK)
        return LIB_STATUS_INVALID_ARGUMENT;
    values.core.configuration.memory_bytes = bytes;
    values.firmware_policy = IBMPC_HARDWARE_BOARD_BASE_CONTRACT_FIRMWARE_POLICY_BUILTIN;
    values.media_policy = IBMPC_HARDWARE_BOARD_BASE_CONTRACT_MEDIA_POLICY_SESSION;
    values.allowed_session_options = allowed;
    if (ibmpc_hardware_board_base_contract_validate(&values, &catalog, request->requested_options) !=
        LIB_STATUS_OK) return LIB_STATUS_INVALID_ARGUMENT;
    out_profile->values = values;
    return ibmpc_hardware_board_base_pc_at_snapshot_copy(out_profile, descriptor, "default-at", floppy);
}

static lib_i32 dll_nxvm_default_descriptor_validate(
    const ibmpc_hardware_board_base_pc_at_descriptor *descriptor)
{
    return !descriptor->kbc_aux_absent &&
        descriptor->firmware_slot == IBMPC_HARDWARE_BOARD_BASE_PC_AT_FIRMWARE_SLOT_GENERIC &&
        ibmpc_hardware_board_base_pc_at_cpu_profile_is_valid(descriptor->cpu_profile) &&
        ibmpc_hardware_board_base_pc_at_fpu_profile_is_valid(descriptor->fpu_profile) &&
        descriptor->hdc_present && !descriptor->planar_parity_present &&
        descriptor->fdc_installed_mask == 0x01u &&
        descriptor->fdc_double_sided_mask == 0x01u &&
        descriptor->fdc_cylinder_count[0u] == 80u &&
        descriptor->fdc_track_zero_active_low_mask == 0u &&
        descriptor->fdc_diagnostic_port == 0u &&
        descriptor->fdc_diagnostic_read_value == 0u &&
        !descriptor->kbc_input_port_configured && descriptor->kbc_input_port == 0u &&
        descriptor->refresh_status_source ==
            IBMPC_HARDWARE_BOARD_AT_PLANAR_PARITY_REFRESH_STATUS_PIT_COUNTER_1 &&
        descriptor->refresh_status_toggle_ticks == 0u &&
        descriptor->time_axis.kind == X86_CORE_BASE_MACHINE_TIME_AXIS_UNQUALIFIED &&
        descriptor->time_axis.ticks_per_second == 0u &&
        descriptor->ega_present && !descriptor->cga_memory &&
        !descriptor->diskette_drive_a_field_upgrade &&
        descriptor->hdc.protocol == IBMPC_HARDWARE_BOARD_BASE_HDC_PROTOCOL_ATA_PIO &&
        ibmpc_hardware_board_base_hdc_has_primary_ports(&descriptor->hdc.bus.task_file) &&
        descriptor->hdc.irq == 14u && descriptor->hdc.bus.task_file.lba28_supported;
}
