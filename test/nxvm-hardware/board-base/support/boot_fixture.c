#include "nxvm-hardware/chips/xtkeyboard/xtkeyboard_interface.h"
#include "nxvm-hardware/board-base/xt_binding_interface.h"
#include "boot_fixture_interface.h"
#include "nxvm-hardware/board-base/vadp.h"
#include "nxvm-hardware/board-base/machine_board_state.h"
#include "nxvm-hardware/board-base/fdc.h"
#include "../../board-at/support/boot_fixture_interface.h"
#include "../../board-xt/support/boot_fixture_interface.h"

lib_status nxvm_hardware_test_board_base_support_boot_video(const nxvm_hardware_board_base_state *board,
    nxvm_hardware_chips_video_bus_observation *observation)
{
    return nxvm_hardware_board_base_vadp_observe_bus(board->shared_vadp, observation);
}

lib_u8 nxvm_hardware_test_board_base_support_boot_pit_output(const nxvm_hardware_board_base_state *board,
    lib_u8 channel)
{
    return nxvm_hardware_chips_pit825x_get_output(board->shared_pit, channel);
}

lib_u8 nxvm_hardware_test_board_base_support_boot_fdc_dor(const nxvm_hardware_board_base_state *board)
{
    return board->fdc->data.dor;
}

void nxvm_hardware_test_board_base_support_boot_bind_fdc_observer(nxvm_hardware_board_base_state *board,
    const nxvm_hardware_board_base_fdc_terminal_observation_provider *provider)
{
    board->fdc->connect.observation_provider = *provider;
}

nxvm_hardware_chips_dma8237_signals nxvm_hardware_test_board_base_support_boot_dma_signals(const nxvm_hardware_board_base_state *board,
    lib_u8 controller)
{
    return nxvm_hardware_board_base_dma_get_signals(board->shared_dma, controller);
}

lib_bool nxvm_hardware_test_board_base_support_boot_bat_ready(const nxvm_hardware_board_base_state *board)
{
    return nxvm_hardware_test_board_at_support_at_boot_bat_ready(board->shared_kbc);
}

lib_bool nxvm_hardware_test_board_base_support_boot_keyboard_irq(const nxvm_hardware_board_base_state *board)
{
    return nxvm_hardware_board_base_pic_irq_source_is_asserted(board->keyboard_irq1_source);
}

lib_status nxvm_hardware_test_board_base_support_boot_keyboard_repeat(const nxvm_hardware_board_base_state *board,
    lib_u64 *ticks)
{
    return nxvm_hardware_test_board_at_support_at_boot_keyboard_repeat(board->shared_kbc, ticks);
}

lib_status nxvm_hardware_test_board_base_support_boot_ppi_output(const nxvm_hardware_board_base_state *board,
    lib_u8 selector, nxvm_hardware_chips_ppi8255_pins *pins)
{
    return nxvm_hardware_test_board_xt_support_xt_boot_ppi_output(board->xt_ppi_keyboard, selector, pins);
}

lib_status nxvm_hardware_test_board_base_support_boot_xt_keyboard_event(const nxvm_hardware_board_base_state *board,
    lib_u64 *ticks)
{
    return nxvm_hardware_chips_xtkeyboard_ticks_until_event(board->xt_keyboard, ticks);
}

lib_bool nxvm_hardware_test_board_base_support_boot_xt_byte_ready(const nxvm_hardware_board_base_state *board)
{
    return nxvm_hardware_test_board_xt_support_xt_boot_byte_ready(board->xt_ppi_keyboard);
}

lib_u8 nxvm_hardware_test_board_base_support_boot_pic_mask(const nxvm_hardware_board_base_state *board)
{
    lib_u8 mask = 0u;
    nxvm_hardware_board_base_pic_read_register(board->shared_pic_master, 1u, &mask);
    return mask;
}

nxvm_hardware_board_base_controller_timing_rule nxvm_hardware_test_board_base_support_boot_pit_rule(
    const nxvm_hardware_board_base_state *board)
{
    return board->controller_timing.pit_clock;
}

lib_bool nxvm_hardware_test_board_base_support_boot_refresh_request(nxvm_hardware_board_base_state *board,
    lib_u8 *address)
{
    return nxvm_hardware_board_base_refresh_request(board, address);
}

lib_u32 nxvm_hardware_test_board_base_support_boot_raster_phase(const nxvm_hardware_board_base_state *board)
{
    return board != LIB_NULL && board->shared_vadp != LIB_NULL ?
        nxvm_hardware_test_chips_video_support_raster_phase(board->shared_vadp->chip) : 0u;
}

lib_bool nxvm_hardware_test_board_base_support_boot_capture_registers(const nxvm_hardware_board_base_state *board,
    nxvm_hardware_test_chips_video_support_registers *registers)
{
    return board != LIB_NULL && board->shared_vadp != LIB_NULL &&
        nxvm_hardware_test_chips_video_support_capture_registers(board->shared_vadp->chip, registers);
}
