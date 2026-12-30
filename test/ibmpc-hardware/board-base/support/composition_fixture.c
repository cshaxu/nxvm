#include "lib/types/memory_interface.h"
#include "composition_fixture_interface.h"
#include "ibmpc-hardware/board-base/machine_board_state.h"
#include "../pic_fixture.h"
#include "../../board-at/support/command_fixture_interface.h"

lib_bool ibmpc_hardware_test_board_base_support_plan_timing_matches(const ibmpc_hardware_board_base_plan *plan,
    const ibmpc_hardware_board_base_config *expected,
    const ibmpc_hardware_board_base_controller_timing_rules *controller_timing)
{
    const ibmpc_hardware_board_base_config *config = &plan->configuration;
    return config->ticks_per_instruction == expected->ticks_per_instruction &&
        lib_memory_compare(&config->instruction_timing, &expected->instruction_timing,
            sizeof(config->instruction_timing)) == 0 &&
        lib_memory_compare(&config->transaction_contract, &expected->transaction_contract,
            sizeof(config->transaction_contract)) == 0 &&
        lib_memory_compare(&config->clock_plan, &expected->clock_plan,
            sizeof(config->clock_plan)) == 0 &&
        lib_memory_compare(&config->time_axis, &expected->time_axis,
            sizeof(config->time_axis)) == 0 &&
        config->kbc_typematic_initial_ticks == expected->kbc_typematic_initial_ticks &&
        config->kbc_typematic_repeat_ticks == expected->kbc_typematic_repeat_ticks &&
        config->kbc_command_response_ticks == expected->kbc_command_response_ticks &&
        config->kbc_command_response_status_polls == expected->kbc_command_response_status_polls &&
        lib_memory_compare(&plan->controller_timing, controller_timing,
            sizeof(plan->controller_timing)) == 0;
}

lib_bool ibmpc_hardware_test_board_base_support_instances_are_distinct(const ibmpc_hardware_board_base_state *first,
    const ibmpc_hardware_board_base_state *second)
{
    return first->shared_rtc != second->shared_rtc &&
        first->fdc != second->fdc && first->hdc != second->hdc;
}

ibmpc_hardware_test_board_base_support_plan_observation ibmpc_hardware_test_board_base_support_capture_plan(const ibmpc_hardware_board_base_plan *plan)
{
    return (ibmpc_hardware_test_board_base_support_plan_observation) {
        .memory_bytes = plan->configuration.memory_bytes,
        .cpu_profile = plan->configuration.cpu_profile,
        .fpu_profile = plan->configuration.fpu_profile,
        .retirement_time_contract = plan->configuration.retirement_time_contract,
        .l1_compatibility_policy = plan->configuration.l1_compatibility_policy,
        .cpu_80386_cr_mov_ignores_mod = plan->configuration.cpu_80386_cr_mov_ignores_mod,
        .kbc_typematic_initial_ticks = plan->configuration.kbc_typematic_initial_ticks,
        .kbc_typematic_repeat_ticks = plan->configuration.kbc_typematic_repeat_ticks,
        .kbc_command_response_ticks = plan->configuration.kbc_command_response_ticks,
        .time_axis_kind = plan->configuration.time_axis.kind,
        .controller_timing = plan->controller_timing
    };
}

ibmpc_hardware_test_board_base_support_composition_observation ibmpc_hardware_test_board_base_support_capture_composition(
    const ibmpc_hardware_board_base_state *board)
{
    return (ibmpc_hardware_test_board_base_support_composition_observation) {
        .fdc = board->fdc_topology.config,
        .hdc = board->hdc_topology.config,
        .rtc_irq = board->rtc_cmos_config.irq,
        .rtc_provenance = board->rtc_cmos_config.timing.provenance,
        .drive_cylinders = board->fdc_topology.drives.cylinder_count[0u],
        .dma_configured = board->dma_configured,
        .dma_wiring = board->dma_wiring,
        .dma_clock = {board->dma_clock.numerator, board->dma_clock.denominator, board->dma_clock.reset_phase},
        .pit_clock = {board->pit_clock.numerator, board->pit_clock.denominator, board->pit_clock.reset_phase},
        .auxiliary_pit_clock = {board->auxiliary_pit_clock.numerator, board->auxiliary_pit_clock.denominator,
            board->auxiliary_pit_clock.reset_phase},
        .rtc_clock = {board->rtc_clock.numerator, board->rtc_clock.denominator, board->rtc_clock.reset_phase},
        .vadp_clock = {board->vadp_clock.numerator, board->vadp_clock.denominator, board->vadp_clock.reset_phase},
        .rtc_ticks_per_second = board->rtc_cmos_config.ticks_per_second,
        .controller_timing = board->controller_timing,
        .drives = board->fdc_topology.drives,
        .auxiliary_pit_configured = board->auxiliary_pit != LIB_NULL,
        .fdc_configured = board->fdc_configured,
        .hdc_configured = board->hdc_configured,
        .rtc_cmos_configured = board->rtc_cmos_configured
    };
}

lib_status ibmpc_hardware_test_board_base_support_dma_duplicate_bind(ibmpc_hardware_board_base_state *board, lib_u8 channel,
    const ibmpc_hardware_board_base_dma_channel_provider *provider, ibmpc_hardware_board_base_dma_request_binding *request)
{
    return ibmpc_hardware_board_base_dma_bind_channel(board->shared_dma, channel,
        provider, request, request);
}

lib_status ibmpc_hardware_test_board_base_support_dma_bind_channel(ibmpc_hardware_board_base_state *board, lib_u8 channel,
    const ibmpc_hardware_board_base_dma_channel_provider *provider, void *context,
    ibmpc_hardware_board_base_dma_request_binding *request)
{
    return ibmpc_hardware_board_base_dma_bind_channel(board->shared_dma, channel,
        provider, context, request);
}

lib_bool ibmpc_hardware_test_board_base_support_dma_has_pending_request(const ibmpc_hardware_board_base_state *board)
{
    return ibmpc_hardware_board_base_dma_has_pending_request(board->shared_dma);
}

void ibmpc_hardware_test_board_base_support_dma_request_assert(ibmpc_hardware_board_base_state *board,
    const ibmpc_hardware_board_base_dma_request_binding *request)
{
    ibmpc_hardware_board_base_dma_request_assert(board->shared_dma, request);
}

void ibmpc_hardware_test_board_base_support_pit_advance(ibmpc_hardware_board_base_state *board, lib_u64 ticks)
{
    ibmpc_hardware_chips_pit825x_advance(board->shared_pit, ticks);
}

lib_bool ibmpc_hardware_test_board_base_support_pic_source_matches(ibmpc_hardware_board_base_state *board,
    ibmpc_hardware_test_board_base_support_pic_source source, lib_u8 irq)
{
    ibmpc_hardware_board_base_pic_irq_source *line = source == IBMPC_HARDWARE_TEST_BOARD_BASE_SUPPORT_PIT_IRQ0 ?
        board->shared_pit_irq0_source : (source == IBMPC_HARDWARE_TEST_BOARD_BASE_SUPPORT_KEYBOARD_IRQ1 ?
        board->keyboard_irq1_source : board->keyboard_irq12_source);
    return ibmpc_hardware_test_board_base_pic_source_route(board->shared_pic_master,
        board->shared_pic_slave, line, irq);
}

lib_bool ibmpc_hardware_test_board_base_support_kbc_command_matches(ibmpc_hardware_board_base_state *board,
    x86_core_base_machine_context *machine, lib_u8 command, lib_u8 mask, lib_u8 expected)
{
    return ibmpc_hardware_test_board_at_support_kbc_test_command_matches(board->shared_kbc, machine, command, mask, expected);
}

lib_i32 ibmpc_hardware_test_board_base_support_kbc_read_reply(ibmpc_hardware_board_base_state *board, x86_core_base_machine_context *machine)
{
    return ibmpc_hardware_test_board_at_support_kbc_test_read_reply(board->shared_kbc, machine);
}

lib_status ibmpc_hardware_test_board_base_support_kbc_submit_native_byte(ibmpc_hardware_board_base_state *board, lib_u8 byte)
{
    return ibmpc_hardware_board_at_kbc_submit_native_byte(board->shared_kbc, byte);
}

lib_status ibmpc_hardware_test_board_base_support_kbc_ticks_until_event(const ibmpc_hardware_board_base_state *board,
    lib_u64 *ticks)
{
    return ibmpc_hardware_board_at_kbc_ticks_until_event(board->shared_kbc, ticks);
}

void ibmpc_hardware_test_board_base_support_kbc_advance(ibmpc_hardware_board_base_state *board, lib_u64 ticks)
{
    ibmpc_hardware_board_at_kbc_advance(board->shared_kbc, ticks);
}

lib_i32 ibmpc_hardware_test_board_base_support_pic_unmask_delay_matches(ibmpc_hardware_board_base_state *board,
    lib_u64 expected_ticks)
{
    ibmpc_hardware_board_base_pic_bus *bus = board->shared_pic_master;
    ibmpc_hardware_board_base_pic_irq_source *source = LIB_NULL;
    lib_u64 ticks = 0u;
    lib_i32 failed;
    if (ibmpc_hardware_board_base_pic_write_register(bus, 0u, 0x13u) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_pic_write_register(bus, 1u, 8u) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_pic_write_register(bus, 1u, 1u) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_pic_write_register(bus, 1u, 2u) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_pic_irq_source_bind(&source, bus,
            board->shared_pic_slave, 1u) != LIB_STATUS_OK) return 1;
    ibmpc_hardware_board_base_pic_irq_source_assert(source);
    if (ibmpc_hardware_board_base_pic_write_register(bus, 1u, 0u) != LIB_STATUS_OK) {
        ibmpc_hardware_board_base_pic_irq_source_deassert(source);
        return 1;
    }
    failed = ibmpc_hardware_board_base_pic_ticks_until_event(bus,
        board->shared_pic_slave, &ticks) != LIB_STATUS_OK ||
        ticks != expected_ticks ? 0x0012 : 0;
    ibmpc_hardware_board_base_pic_irq_source_deassert(source);
    return failed;
}
