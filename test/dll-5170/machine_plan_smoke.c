#include "dll-5170/machine_config_interface.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "lib/types/scalar_interface.h"

static lib_i32 dll_5170_test_ibm_5170_plan_is_complete(void)
{
    ibmpc_hardware_board_base_pc_at_plan_snapshot profile;
    ibmpc_hardware_board_base_plan *plan = LIB_NULL;
    lib_status status;

    if (dll_5170_plan_create_memory(0u, &profile) != LIB_STATUS_OK ||
        !ibmpc_hardware_board_base_pc_at_descriptor_is_valid(&profile.descriptor) ||
        profile.values.core.configuration.cpu_profile != X86_CORE_BASE_CPU_PROFILE_80286 ||
        profile.values.core.configuration.memory_bytes != 512u * 1024u ||
        profile.values.core.configuration.pic_topology != IBMPC_HARDWARE_BOARD_BASE_PIC_TOPOLOGY_CASCADED ||
        profile.values.core.configuration.dma_controller_count !=
            IBMPC_HARDWARE_BOARD_BASE_DMA_CONTROLLER_COUNT ||
        profile.values.core.configuration.time_axis.kind !=
            X86_CORE_BASE_MACHINE_TIME_AXIS_MACRO_PROPORTIONAL ||
        profile.values.core.configuration.time_axis.ticks_per_second != 8000000u ||
        profile.values.core.configuration.kbc_output_pulse_ticks != 48u ||
        profile.values.port_leaf_count == 0u || profile.values.irq_route_count != 4u ||
        profile.values.drq_route_count != 1u || !profile.topology.display_present ||
        !profile.topology.dma_present || !profile.topology.rtc_cmos_present ||
        profile.values.firmware_policy != IBMPC_HARDWARE_BOARD_BASE_CONTRACT_FIRMWARE_POLICY_BUILTIN ||
        profile.values.media_policy != IBMPC_HARDWARE_BOARD_BASE_CONTRACT_MEDIA_POLICY_SESSION) return 1;
    status = ibmpc_hardware_board_base_plan_create(&profile.values.core.configuration, &plan);
    if (status == LIB_STATUS_OK) status = ibmpc_hardware_board_base_plan_set_controller_timing_rules(plan,
        &profile.values.core.controller_timing_rules);
    if (status == LIB_STATUS_OK) status = ibmpc_hardware_board_base_plan_set_topology(plan, &profile.topology);
    ibmpc_hardware_board_base_plan_destroy(plan);
    return status != LIB_STATUS_OK;
}

static lib_i32 dll_5170_test_ibm_5170_memory_options_stay_bounded(void)
{
    ibmpc_hardware_board_base_pc_at_plan_snapshot expanded;
    ibmpc_hardware_board_base_pc_at_plan_snapshot rejected;

    if (dll_5170_plan_create_memory(640u * 1024u, &expanded) != LIB_STATUS_OK ||
        expanded.values.core.configuration.memory_bytes != 640u * 1024u ||
        expanded.descriptor.cmos.base_memory_kib != 640u ||
        !expanded.descriptor.unpopulated_extended_memory ||
        expanded.topology.absent_memory_count == 0u ||
        expanded.topology.absent_memory[0].physical_start != 0x00100000u) return 1;
    if (dll_5170_plan_create_memory(1536u * 1024u, &expanded) !=
        LIB_STATUS_OK || expanded.values.core.configuration.memory_bytes !=
            1536u * 1024u || expanded.descriptor.default_memory_bytes !=
            1536u * 1024u || expanded.descriptor.cmos.base_memory_kib != 0x0280u ||
        expanded.descriptor.unpopulated_extended_memory ||
        expanded.values.allowed_session_options != DLL_5170_SESSION_OPTION_MEMORY) {
        return 1;
    }
    return dll_5170_plan_create_memory(3u * 1024u * 1024u, &expanded) != LIB_STATUS_OK ||
        expanded.values.core.configuration.memory_bytes != 3u * 1024u * 1024u ||
        dll_5170_plan_create_memory(1024u * 1024u, &rejected) != LIB_STATUS_INVALID_ARGUMENT ||
        dll_5170_plan_create_memory(1537u * 1024u, &rejected) != LIB_STATUS_INVALID_ARGUMENT ||
        dll_5170_plan_create_memory(4u * 1024u * 1024u, &rejected) != LIB_STATUS_INVALID_ARGUMENT;
}

lib_i32 main(void)
{
    return dll_5170_test_ibm_5170_plan_is_complete() || dll_5170_test_ibm_5170_memory_options_stay_bounded();
}
