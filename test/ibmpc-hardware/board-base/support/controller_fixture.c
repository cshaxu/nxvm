#include "controller_fixture_interface.h"
#include "ibmpc-hardware/board-base/machine_board_state.h"
#include "../fdc_fixture.h"
#include "../hdc_fixture.h"
#include "../dma_fixture.h"

lib_bool ibmpc_hardware_test_board_base_support_fdc_finish_command_wait(ibmpc_hardware_board_base_state *board)
{
    return board != LIB_NULL && ibmpc_hardware_test_board_base_fdc_finish_command_wait(board->fdc);
}

lib_bool ibmpc_hardware_test_board_base_support_fdc_binding_matches(const ibmpc_hardware_board_base_state *board,
    const x86_core_base_machine_context *machine, ibmpc_hardware_board_base_media_id media_id, lib_u8 dma_channel)
{
    return !(board->fdc->connect.drives.media_id[0] != media_id ||
        board->fdc->connect.drives.media_id[1] != IBMPC_HARDWARE_BOARD_BASE_MEDIA_ID_INVALID ||
        board->fdc->connect.dma_request.core_token == 0u ||
        board->fdc->connect.dma_request.channel != dma_channel ||
        board->fdc->connect.irq_source == LIB_NULL ||
        board->shared_pic_master == LIB_NULL || board->shared_pic_slave == LIB_NULL ||
        board->fdc->connect.machine != machine);
}

ibmpc_hardware_board_base_fdc_config ibmpc_hardware_test_board_base_support_fdc_connection_config(
    const ibmpc_hardware_board_base_state *board)
{
    return board->fdc->connect.config;
}

ibmpc_hardware_board_base_fdc_drive_bindings ibmpc_hardware_test_board_base_support_fdc_drive_bindings(
    const ibmpc_hardware_board_base_state *board)
{
    return board->fdc->connect.drives;
}

lib_bool ibmpc_hardware_test_board_base_support_fdc_advance_ticks(ibmpc_hardware_board_base_state *board, lib_u64 ticks)
{
    return ibmpc_hardware_test_board_base_fdc_advance_ticks(board->fdc, ticks);
}

void ibmpc_hardware_test_board_base_support_fdc_reset(ibmpc_hardware_board_base_state *board)
{
    ibmpc_hardware_board_base_fdc_reset(board->fdc);
}

void ibmpc_hardware_test_board_base_support_dma_transfers(ibmpc_hardware_board_base_state *board, x86_core_base_machine_context *machine,
    lib_u64 transfers, lib_u8 controllers)
{
    ibmpc_hardware_test_board_base_dma_transfers(board->shared_dma, machine, machine, transfers, controllers);
}

void ibmpc_hardware_test_board_base_support_fdc_advance(ibmpc_hardware_board_base_state *board)
{
    ibmpc_hardware_test_board_base_fdc_advance(board->fdc);
}

void ibmpc_hardware_test_board_base_support_fdc_refresh(ibmpc_hardware_board_base_state *board)
{
    ibmpc_hardware_board_base_fdc_refresh(board->fdc);
}

lib_bool ibmpc_hardware_test_board_base_support_fdc_interrupt_matches(const ibmpc_hardware_board_base_state *board,
    lib_bool asserted)
{
    return ibmpc_hardware_test_board_base_fdc_interrupt_matches(board->fdc, asserted);
}

lib_status ibmpc_hardware_test_board_base_support_fdc_capture(const ibmpc_hardware_board_base_state *board,
    ibmpc_hardware_chips_fdc8272_observation *observation)
{
    return ibmpc_hardware_chips_fdc8272_capture(board->fdc->chip, observation);
}

lib_u8 ibmpc_hardware_test_board_base_support_controller_scan_interrupt(ibmpc_hardware_board_base_state *board)
{
    return ibmpc_hardware_board_base_pic_scan_interrupt(board->shared_pic_master, board->shared_pic_slave);
}

lib_bool ibmpc_hardware_test_board_base_support_hdc_binding_is_present(const ibmpc_hardware_board_base_state *board)
{
    return !(board->hdc->connect.irq_source == LIB_NULL ||
        board->shared_pic_master == LIB_NULL || board->shared_pic_slave == LIB_NULL);
}

void ibmpc_hardware_test_board_base_support_hdc_service(ibmpc_hardware_board_base_state *board)
{
    ibmpc_hardware_test_board_base_hdc_service(board->hdc);
}

ibmpc_hardware_chips_hdc_observation ibmpc_hardware_test_board_base_support_hdc_observe(const ibmpc_hardware_board_base_state *board)
{
    return ibmpc_hardware_test_board_base_hdc_observe(board->hdc);
}

lib_u8 ibmpc_hardware_test_board_base_support_hdc_irq_pending(const ibmpc_hardware_board_base_state *board)
{
    return ibmpc_hardware_board_base_hdc_irq_pending(board->hdc);
}

ibmpc_hardware_board_base_media_id ibmpc_hardware_test_board_base_support_hdc_slave_media_id(const ibmpc_hardware_board_base_state *board)
{
    return board->hdc->connect.slave_media_id;
}

ibmpc_hardware_board_base_hdc_config ibmpc_hardware_test_board_base_support_hdc_connection_config(const ibmpc_hardware_board_base_state *board)
{
    return board->hdc->connect.config;
}

lib_bool ibmpc_hardware_test_board_base_support_fdc_advance_due(ibmpc_hardware_board_base_state *board)
{
    return ibmpc_hardware_test_board_base_fdc_advance_due(board->fdc);
}

lib_bool ibmpc_hardware_test_board_base_support_fdc_irq_source_is_asserted(const ibmpc_hardware_board_base_state *board)
{
    return ibmpc_hardware_board_base_pic_irq_source_is_asserted(board->fdc->connect.irq_source);
}
