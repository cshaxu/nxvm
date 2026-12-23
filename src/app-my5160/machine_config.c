#include "x86-nxvm/board-base/xt_binding_interface.h"
#include "lib/types/scalar_interface.h"
#include "x86-nxvm/board-base/machine_board_interface.h"

#include "app-my5160/machine_config.h"
#include "x86-nxvm/board-base/floppy_interface.h"

/* Select the Core contract independently of board device wiring. */
#define VM_PROFILE_XT_5160_268_CORE_DEVICE 0x00000001u
#define VM_PROFILE_XT_5160_268_CONTRACT_ID 2u

static const lib_u32 vm_profile_xt_5160_268_contract_ids[] = {
    VM_PROFILE_XT_5160_268_CONTRACT_ID
};

static lib_status vm_profile_xt_5160_268_values_create(
    x86_nxvm_board_contract_values *out_values)
{
    x86_nxvm_board_contract_values values = {0};
    const x86_nxvm_board_contract_catalog catalog = { vm_profile_xt_5160_268_contract_ids,
        sizeof(vm_profile_xt_5160_268_contract_ids) /
            sizeof(vm_profile_xt_5160_268_contract_ids[0]) };

    values.core.id = VM_PROFILE_XT_5160_268_CONTRACT_ID;
    values.core.configuration.memory_bytes = 256u * 1024u;
    values.core.configuration.cpu_profile = X86_CORE_CPU_PROFILE_8088;
    values.core.configuration.fpu_profile = X86_FPU_PROFILE_NONE;
    values.core.configuration.shared_pit_personality =
        X86_PIT_PERSONALITY_8253;
    values.core.configuration.pic_topology =
        X86_NXVM_BOARD_PIC_TOPOLOGY_SINGLE;
    values.core.configuration.dma_controller_count = 1u;
    values.core.configuration.keyboard_topology =
        X86_NXVM_BOARD_KEYBOARD_TOPOLOGY_XT_PPI;
    static const x86_nxvm_board_xt_ppi_keyboard_config keyboard = {0x0060u, 0x0061u, 0x0062u,
            0x0063u, 1u, 0x0du, 0x02u};
    values.core.configuration.keyboard_binding = &x86_nxvm_board_xt_binding;
    values.core.configuration.keyboard_settings = &keyboard;
    /* Manual values feed this explicit macro axis; 8088 retirement has not
     * qualified it as physical machine time. */
    values.core.configuration.time_axis =
        (x86_core_machine_time_axis) {X86_CORE_MACHINE_TIME_AXIS_MACRO_PROPORTIONAL, 4772727u};
    values.core.configuration.l1_compatibility_policy =
        X86_CORE_MACHINE_L1_COMPATIBILITY_BOUNDED_PROGRESS;
    /* IBM derives the 8253 input (1.193182 MHz) as one quarter of the
     * 4.772727 MHz CPU board clock. This is frozen board data, not a
     * profile scheduler or another guest clock. */
    values.core.configuration.clock_plan.pit =
        (x86_core_machine_clock_ratio) {1u, 4u, 0u};
    values.core.configuration.clock_plan.dma =
        (x86_core_machine_clock_ratio) {1u, 1u, 0u};
    values.core.controller_timing_rules =
        (x86_nxvm_board_controller_timing_rules) {
            X86_NXVM_BOARD_CONTROLLER_TIMING_RULE_L2_FALLBACK,
            X86_NXVM_BOARD_CONTROLLER_TIMING_RULE_L2_FALLBACK,
            X86_NXVM_BOARD_CONTROLLER_TIMING_RULE_L2_FALLBACK,
            X86_NXVM_BOARD_CONTROLLER_TIMING_RULE_SOURCE_RATIONAL_CLOCK,
            X86_NXVM_BOARD_CONTROLLER_TIMING_RULE_L2_FALLBACK};
    values.core.configuration.ticks_per_instruction = 1u;
    values.enabled_devices = VM_PROFILE_XT_5160_268_CORE_DEVICE;
    values.firmware_policy = X86_NXVM_BOARD_CONTRACT_FIRMWARE_POLICY_BYOB;
    values.media_policy = X86_NXVM_BOARD_CONTRACT_MEDIA_POLICY_NONE;
    values.allowed_session_options = 0u;
    if (x86_nxvm_board_contract_validate(&values, &catalog, 0u) != LIB_STATUS_OK) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    *out_values = values;
    return LIB_STATUS_OK;
}

lib_status vm_profile_xt_5160_268_plan_create(
    vm_profile_xt_5160_268_plan_snapshot *out_profile,
    lib_bool xebec_rom_present)
{
    if (out_profile == LIB_NULL) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    if (vm_profile_xt_5160_268_values_create(&out_profile->values) != LIB_STATUS_OK) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    out_profile->topology = (x86_nxvm_board_plan_topology) {0};
    /* The fixed 256 KiB board leaves these windows unpopulated and POST probes
     * them as open bus.  A selected Xebec ROM is a frozen construction input:
     * only that configuration gives C8000h--C9FFFh to immutable firmware. */
    out_profile->topology.absent_memory_count = xebec_rom_present ? 4u : 3u;
    out_profile->topology.absent_memory[0] =
        (x86_nxvm_board_absent_memory_config) {0x00040000u, 0x00060000u, 0xffu};
    out_profile->topology.absent_memory[1] =
        (x86_nxvm_board_absent_memory_config) {0x000a0000u, 0x00018000u, 0xffu};
    out_profile->topology.absent_memory[2] =
        (x86_nxvm_board_absent_memory_config) {0x000c0000u,
            xebec_rom_present ? 0x00008000u : 0x00030000u, 0xffu};
    if (xebec_rom_present) {
        out_profile->topology.absent_memory[3] =
            (x86_nxvm_board_absent_memory_config) {0x000d0000u, 0x00020000u, 0xffu};
    }
    /* The selected IBM CGA is one VADP-owned aperture and port grammar.
     * These scheduling quanta are the existing non-physical VADP contract;
     * selected-adapter physical timing remains a later receiver. */
    out_profile->topology.display_present = LIB_TRUE;
    out_profile->topology.display = (x86_nxvm_board_display_config) {
        .text_timing = {48u, 8u, 8u},
        .cga_memory = &x86_video_cga_aperture,
        .ports = {0u, 0u, 0u, 0u, 0u, 0u, 0x03d4u, 0x03dau}
    };
    out_profile->topology.dma_present = LIB_TRUE;
    out_profile->topology.dma = (x86_nxvm_board_dma_wiring) {
        .fdc_channel = 2u, .controller_count = 1u,
        .cascade_channel = 0u};
    out_profile->topology.fdc_present = LIB_TRUE;
    out_profile->topology.fdc_drives = (x86_nxvm_board_fdc_drive_bindings) {{
        VM_PROFILE_XT_5160_268_FDD_MEDIA_ID, X86_NXVM_BOARD_MEDIA_ID_INVALID,
        X86_NXVM_BOARD_MEDIA_ID_INVALID, X86_NXVM_BOARD_MEDIA_ID_INVALID}, 0x01u, 0x01u,
        {40u, 0u, 0u, 0u}, 0u, {0}};
    out_profile->topology.fdc_drives.channel =
        x86_nxvm_board_floppy_channel_get(X86_NXVM_BOARD_FLOPPY_525_360K);
    out_profile->topology.fdc = (x86_nxvm_board_fdc_config) {0x03f2u, 0x03f4u,
        0x03f5u, 0u, 0u, 6u, 2u, 0x0fu,
        4772727u, 0u, 0u, LIB_FALSE, 0u, LIB_FALSE, X86_FDC_MODEL_8272A};
    out_profile->topology.hdc_present = LIB_TRUE;
    out_profile->topology.hdc_media_id = VM_PROFILE_XT_5160_268_HDD_MEDIA_ID;
    out_profile->topology.hdc_slave_media_id = X86_NXVM_BOARD_MEDIA_ID_INVALID;
    out_profile->topology.hdc = (x86_nxvm_board_hdc_config) {
        .protocol = X86_NXVM_BOARD_HDC_PROTOCOL_XEBEC_XT, .model = &x86_nxvm_board_xebec, .irq = 5u,
        .service = {250u, 0u},
        .bus.xebec = {0x0320u, 0x0321u, 0x0322u, 0x0323u, 3u,
            X86_NXVM_BOARD_XEBEC_DRIVE_TYPE_2,
            {X86_NXVM_BOARD_XEBEC_TYPE_2_LOGICAL_SECTOR_COUNT,
             X86_NXVM_BOARD_XEBEC_TYPE_2_BYTES_PER_SECTOR,
             X86_NXVM_BOARD_XEBEC_TYPE_2_CYLINDERS,
             X86_NXVM_BOARD_XEBEC_TYPE_2_HEADS,
             X86_NXVM_BOARD_XEBEC_TYPE_2_SECTORS_PER_TRACK}}};
    return LIB_STATUS_OK;
}
