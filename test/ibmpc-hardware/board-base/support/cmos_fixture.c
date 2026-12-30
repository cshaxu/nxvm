#include "lib/types/file_interface.h"
#include "cmos_fixture_interface.h"
#include "ibmpc-hardware/board-base/machine_board_state.h"
#include "ibmpc-hardware/board-base/pic_bus_interface.h"
void ibmpc_hardware_test_board_base_support_cmos_advance(ibmpc_hardware_board_base_state *board, lib_u64 ticks)
{
    ibmpc_hardware_chips_rtc146818_advance(board->shared_rtc, ticks);
    ibmpc_hardware_board_base_pic_refresh(board->shared_pic_master, board->shared_pic_slave);
}

lib_u8 ibmpc_hardware_test_board_base_support_cmos_scan_interrupt(ibmpc_hardware_board_base_state *board)
{
    return ibmpc_hardware_board_base_pic_scan_interrupt(board->shared_pic_master,
        board->shared_pic_slave);
}

lib_u8 ibmpc_hardware_test_board_base_support_cmos_get_interrupt(ibmpc_hardware_board_base_state *board)
{
    return ibmpc_hardware_board_base_pic_get_interrupt(board->shared_pic_master,
        board->shared_pic_slave);
}

void ibmpc_hardware_test_board_base_support_cmos_reset(ibmpc_hardware_board_base_state *board)
{
    ibmpc_hardware_chips_rtc146818_reset(board->shared_rtc);
}

lib_u8 ibmpc_hardware_test_board_base_support_cmos_read_register(const ibmpc_hardware_board_base_state *board, lib_u8 index)
{
    return ibmpc_hardware_chips_rtc146818_read_register(board->shared_rtc, index);
}

void ibmpc_hardware_test_board_base_support_cmos_report_failure(ibmpc_hardware_board_base_state *board, lib_i32 failed)
{
    lib_c_printf("RTC probe failed=%04x: second=%u hour=%u B=%02x\n", failed,
        ibmpc_hardware_chips_rtc146818_read_register(board->shared_rtc, IBMPC_HARDWARE_CHIPS_RTC146818_SECOND),
        ibmpc_hardware_chips_rtc146818_read_register(board->shared_rtc, IBMPC_HARDWARE_CHIPS_RTC146818_HOUR),
        ibmpc_hardware_chips_rtc146818_read_register(board->shared_rtc, IBMPC_HARDWARE_CHIPS_RTC146818_REG_B));
}
