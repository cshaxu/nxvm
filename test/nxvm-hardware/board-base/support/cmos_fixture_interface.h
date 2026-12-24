#ifndef TEST_BOARD_CMOS_FIXTURE_H
#define TEST_BOARD_CMOS_FIXTURE_H
#include "nxvm-hardware/board-base/machine_board_interface.h"

void test_board_cmos_advance(nxvm_hardware_board_base_state *board, lib_u64 ticks);
lib_u8 test_board_cmos_scan_interrupt(nxvm_hardware_board_base_state *board);
lib_u8 test_board_cmos_get_interrupt(nxvm_hardware_board_base_state *board);
void test_board_cmos_reset(nxvm_hardware_board_base_state *board);
lib_u8 test_board_cmos_read_register(const nxvm_hardware_board_base_state *board, lib_u8 index);
void test_board_cmos_report_failure(nxvm_hardware_board_base_state *board, lib_i32 failed);
#endif
