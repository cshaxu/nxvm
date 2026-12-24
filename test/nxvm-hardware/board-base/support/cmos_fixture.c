#include "lib/types/file_interface.h"
#include "cmos_fixture_interface.h"
#include "nxvm-hardware/board-base/machine_board_state.h"
#include "nxvm-hardware/board-base/pic_bus_interface.h"
void nxvm_hardware_test_board_base_support_cmos_advance(nxvm_hardware_board_base_state *board, lib_u64 ticks)
{
    x86_rtc_advance(board->shared_rtc, ticks);
    nxvm_hardware_board_base_pic_refresh(board->shared_pic_master, board->shared_pic_slave);
}

lib_u8 nxvm_hardware_test_board_base_support_cmos_scan_interrupt(nxvm_hardware_board_base_state *board)
{
    return nxvm_hardware_board_base_pic_scan_interrupt(board->shared_pic_master,
        board->shared_pic_slave);
}

lib_u8 nxvm_hardware_test_board_base_support_cmos_get_interrupt(nxvm_hardware_board_base_state *board)
{
    return nxvm_hardware_board_base_pic_get_interrupt(board->shared_pic_master,
        board->shared_pic_slave);
}

void nxvm_hardware_test_board_base_support_cmos_reset(nxvm_hardware_board_base_state *board)
{
    x86_rtc_reset(board->shared_rtc);
}

lib_u8 nxvm_hardware_test_board_base_support_cmos_read_register(const nxvm_hardware_board_base_state *board, lib_u8 index)
{
    return x86_rtc_read_register(board->shared_rtc, index);
}

void nxvm_hardware_test_board_base_support_cmos_report_failure(nxvm_hardware_board_base_state *board, lib_i32 failed)
{
    lib_c_printf("RTC probe failed=%04x: second=%u hour=%u B=%02x\n", failed,
        x86_rtc_read_register(board->shared_rtc, X86_RTC_SECOND),
        x86_rtc_read_register(board->shared_rtc, X86_RTC_HOUR),
        x86_rtc_read_register(board->shared_rtc, X86_RTC_REG_B));
}
