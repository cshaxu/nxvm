#include "ibmpc-hardware/chips/xtkeyboard/xtkeyboard_interface.h"
#include "ibmpc-hardware/board-base/xt_binding_interface.h"
#include "boot_fixture_interface.h"
#include "ibmpc-hardware/board-base/vadp.h"
#include "ibmpc-hardware/board-base/machine_board_state.h"
#include "ibmpc-hardware/board-base/fdc.h"
#include "../../board-at/support/boot_fixture_interface.h"
#include "../../board-xt/support/boot_fixture_interface.h"

lib_status ibmpc_hardware_test_board_base_support_boot_video(const ibmpc_hardware_board_base_state *board,
    ibmpc_hardware_chips_video_bus_observation *observation)
{
    return ibmpc_hardware_board_base_vadp_observe_bus(board->shared_vadp, observation);
}

lib_u8 ibmpc_hardware_test_board_base_support_boot_pit_output(const ibmpc_hardware_board_base_state *board,
    lib_u8 channel)
{
    return ibmpc_hardware_chips_pit825x_get_output(board->shared_pit, channel);
}

lib_u8 ibmpc_hardware_test_board_base_support_boot_fdc_dor(const ibmpc_hardware_board_base_state *board)
{
    return board->fdc->data.dor;
}

void ibmpc_hardware_test_board_base_support_boot_bind_fdc_observer(ibmpc_hardware_board_base_state *board,
    const ibmpc_hardware_board_base_fdc_terminal_observation_provider *provider)
{
    board->fdc->connect.observation_provider = *provider;
}

ibmpc_hardware_chips_dma8237_signals ibmpc_hardware_test_board_base_support_boot_dma_signals(const ibmpc_hardware_board_base_state *board,
    lib_u8 controller)
{
    return ibmpc_hardware_board_base_dma_get_signals(board->shared_dma, controller);
}

lib_bool ibmpc_hardware_test_board_base_support_boot_bat_ready(const ibmpc_hardware_board_base_state *board)
{
    return ibmpc_hardware_test_board_at_support_at_boot_bat_ready(board->shared_kbc);
}

lib_bool ibmpc_hardware_test_board_base_support_boot_keyboard_irq(const ibmpc_hardware_board_base_state *board)
{
    return ibmpc_hardware_board_base_pic_irq_source_is_asserted(board->keyboard_irq1_source);
}

lib_status ibmpc_hardware_test_board_base_support_boot_keyboard_repeat(const ibmpc_hardware_board_base_state *board,
    lib_u64 *ticks)
{
    return ibmpc_hardware_test_board_at_support_at_boot_keyboard_repeat(board->shared_kbc, ticks);
}

lib_status ibmpc_hardware_test_board_base_support_boot_ppi_output(const ibmpc_hardware_board_base_state *board,
    lib_u8 selector, ibmpc_hardware_chips_ppi8255_pins *pins)
{
    return ibmpc_hardware_test_board_xt_support_xt_boot_ppi_output(board->xt_ppi_keyboard, selector, pins);
}

lib_status ibmpc_hardware_test_board_base_support_boot_xt_keyboard_event(const ibmpc_hardware_board_base_state *board,
    lib_u64 *ticks)
{
    return ibmpc_hardware_chips_xtkeyboard_ticks_until_event(board->xt_keyboard, ticks);
}

lib_bool ibmpc_hardware_test_board_base_support_boot_xt_byte_ready(const ibmpc_hardware_board_base_state *board)
{
    return ibmpc_hardware_test_board_xt_support_xt_boot_byte_ready(board->xt_ppi_keyboard);
}

lib_u8 ibmpc_hardware_test_board_base_support_boot_pic_mask(const ibmpc_hardware_board_base_state *board)
{
    lib_u8 mask = 0u;
    ibmpc_hardware_board_base_pic_read_register(board->shared_pic_master, 1u, &mask);
    return mask;
}

ibmpc_hardware_board_base_controller_timing_rule ibmpc_hardware_test_board_base_support_boot_pit_rule(
    const ibmpc_hardware_board_base_state *board)
{
    return board->controller_timing.pit_clock;
}

lib_bool ibmpc_hardware_test_board_base_support_boot_refresh_request(ibmpc_hardware_board_base_state *board,
    lib_u8 *address)
{
    return ibmpc_hardware_board_base_refresh_request(board, address);
}

lib_u32 ibmpc_hardware_test_board_base_support_boot_raster_phase(const ibmpc_hardware_board_base_state *board)
{
    return board != LIB_NULL && board->shared_vadp != LIB_NULL ?
        ibmpc_hardware_test_chips_video_support_raster_phase(board->shared_vadp->chip) : 0u;
}

lib_bool ibmpc_hardware_test_board_base_support_boot_capture_registers(const ibmpc_hardware_board_base_state *board,
    ibmpc_hardware_test_chips_video_support_registers *registers)
{
    return board != LIB_NULL && board->shared_vadp != LIB_NULL &&
        ibmpc_hardware_test_chips_video_support_capture_registers(board->shared_vadp->chip, registers);
}
