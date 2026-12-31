#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include <stdio.h>

#include "app-default/machine_config_interface.h"

lib_i32 main(void)
{
    const ibmpc_hardware_board_base_pc_at_descriptor *profile =
        app_default_default_pc_at_descriptor_get();
    const ibmpc_hardware_board_at_port_leaf *cmos_index;
    const ibmpc_hardware_board_at_port_leaf *cmos_data;
    const ibmpc_hardware_board_at_port_leaf *fdc_data;
    const ibmpc_hardware_board_at_port_leaf *memory_control;
    const ibmpc_hardware_board_at_route *fdc_route;
    const ibmpc_hardware_board_at_route *aux_route;
    ibmpc_hardware_board_base_pc_at_cpu_contract contract;
    ibmpc_hardware_board_base_config configuration;
    ibmpc_hardware_board_base_controller_timing_rules timing_rules;

    if (profile == LIB_NULL ||
        lib_text_compare(profile->identity, "default-pc-at") != 0 ||
        profile->rom.linear_start != 0xfffffff0u ||
        profile->rom.physical_start != 0x000ffff0u ||
        profile->rom.bytes != 16u ||
        profile->rom.reset_segment != 0xf000u ||
        profile->rom.reset_offset != 0xfff0u ||
        profile->cpu_profile != X86_CORE_BASE_CPU_PROFILE_80386 ||
        profile->fpu_profile != X86_CORE_BASE_FPU_PROFILE_NONE ||
        profile->clock_plan.dma.numerator != 1u ||
        profile->clock_plan.dma.denominator != 1u ||
        profile->clock_plan.pit.numerator != 596591u ||
        profile->clock_plan.pit.denominator != 4000000u ||
        profile->clock_plan.rtc.numerator != 1u ||
        profile->clock_plan.rtc.denominator != 1u ||
        profile->clock_plan.vadp.numerator != 1u ||
        profile->clock_plan.vadp.denominator != 1u ||
        profile->clock_plan.kbc.numerator != 1u ||
        profile->clock_plan.kbc.denominator != 1u ||
        profile->clock_plan.provider.numerator != 1u ||
        profile->clock_plan.provider.denominator != 1u ||
        profile->controller_timing_rules.pic_visibility !=
            IBMPC_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_L2_FALLBACK ||
        profile->controller_timing_rules.dma_clock !=
            IBMPC_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_L2_FALLBACK ||
        profile->controller_timing_rules.dma_service !=
            IBMPC_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_L2_FALLBACK ||
        profile->controller_timing_rules.pit_clock !=
            IBMPC_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_L2_FALLBACK ||
        profile->controller_timing_rules.rtc_clock !=
            IBMPC_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_L2_FALLBACK ||
        profile->kbc_typematic_initial_ticks != 0u ||
        profile->kbc_typematic_repeat_ticks != 0u ||
        profile->kbc_command_response_ticks != 0u ||
        profile->cga_text_timing.active_display_ticks != 48u ||
        profile->cga_text_timing.horizontal_blank_ticks != 8u ||
        profile->cga_text_timing.vertical_retrace_ticks != 8u ||
        profile->cmos.equipment != 0x21u ||
        profile->cmos.base_memory_kib != 0x027fu ||
        profile->cmos.fixed_disk_type != 0xf0u ||
        profile->cmos.fixed_disk_type_extended_0 != 0x2fu ||
        profile->route_count != 5u || profile->firmware_service_count != 13u ||
        !ibmpc_hardware_board_base_pc_at_descriptor_is_valid(profile)) return 1;

    if (!ibmpc_hardware_board_base_pc_at_cpu_contract_select(profile,
            X86_CORE_BASE_CPU_PROFILE_DEFAULT, X86_CORE_BASE_FPU_PROFILE_NONE,
            &contract) || contract.cpu_profile != profile->cpu_profile ||
        contract.fpu_profile != profile->fpu_profile ||
        contract.ticks_per_instruction != profile->ticks_per_instruction ||
        lib_memory_compare(&contract.instruction_timing, &profile->instruction_timing,
            sizeof(contract.instruction_timing)) != 0 ||
        lib_memory_compare(&contract.transaction_contract, &profile->transaction_contract,
            sizeof(contract.transaction_contract)) != 0 ||
        lib_memory_compare(&contract.clock_plan, &profile->clock_plan,
            sizeof(contract.clock_plan)) != 0 ||
        lib_memory_compare(&contract.controller_timing_rules,
            &profile->controller_timing_rules,
            sizeof(contract.controller_timing_rules)) != 0 ||
        !ibmpc_hardware_board_base_pc_at_cpu_contract_select(profile,
            X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_FPU_PROFILE_8087,
            &contract) || contract.cpu_profile != X86_CORE_BASE_CPU_PROFILE_8086 ||
        contract.fpu_profile != X86_CORE_BASE_FPU_PROFILE_8087 ||
        ibmpc_hardware_board_base_pc_at_cpu_contract_select(profile,
            (x86_core_base_cpu_profile)0xffu, X86_CORE_BASE_FPU_PROFILE_NONE,
            &contract) || ibmpc_hardware_board_base_pc_at_cpu_contract_select(profile,
            X86_CORE_BASE_CPU_PROFILE_80386, (x86_core_base_fpu_profile)0xffu,
            &contract)) return 1;

    cmos_index = ibmpc_hardware_board_at_port_leaf_find(profile->port_leaves, profile->port_leaf_count,
        ibmpc_hardware_board_base_pc_at_enabled_devices(profile),
        IBMPC_HARDWARE_BOARD_AT_DEVICE_CMOS, 0x0070u);
    cmos_data = ibmpc_hardware_board_at_port_leaf_find(profile->port_leaves, profile->port_leaf_count,
        ibmpc_hardware_board_base_pc_at_enabled_devices(profile),
        IBMPC_HARDWARE_BOARD_AT_DEVICE_CMOS, 0x0071u);
    fdc_data = ibmpc_hardware_board_at_port_leaf_find(profile->port_leaves, profile->port_leaf_count,
        ibmpc_hardware_board_base_pc_at_enabled_devices(profile),
        IBMPC_HARDWARE_BOARD_AT_DEVICE_FDC, 0x03f5u);
    memory_control = ibmpc_hardware_board_at_port_leaf_find(profile->port_leaves, profile->port_leaf_count,
        ibmpc_hardware_board_base_pc_at_enabled_devices(profile),
        IBMPC_HARDWARE_BOARD_AT_DEVICE_MEMORY_CONTROL, 0x0092u);
    fdc_route = ibmpc_hardware_board_at_route_find(profile->routes, profile->route_count,
        IBMPC_HARDWARE_BOARD_AT_ROUTE_FDC_IRQ6_DMA2);
    aux_route = ibmpc_hardware_board_at_route_find(profile->routes, profile->route_count,
        IBMPC_HARDWARE_BOARD_AT_ROUTE_KBC_AUX_IRQ12);
    if (cmos_index == LIB_NULL || cmos_index->read || !cmos_index->write ||
        cmos_data == LIB_NULL || !cmos_data->read || !cmos_data->write ||
        fdc_data == LIB_NULL || !fdc_data->read || !fdc_data->write ||
        memory_control == LIB_NULL || !memory_control->read ||
        !memory_control->write ||
        fdc_route == LIB_NULL || fdc_route->irq != 6u ||
        fdc_route->dma_channel != 2u || aux_route == LIB_NULL ||
        aux_route->irq != 12u || aux_route->dma_channel !=
        IBMPC_HARDWARE_BOARD_AT_NO_DMA_CHANNEL ||
        !ibmpc_hardware_board_base_pc_at_core_config_materialize(profile, &contract,
            &configuration, &timing_rules) || configuration.kbc_aux_absent) return 1;

    puts("DEFAULT-PC-AT-PROFILE:OK");
    return 0;
}
