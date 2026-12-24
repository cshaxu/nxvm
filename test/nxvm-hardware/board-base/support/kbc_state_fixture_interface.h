#ifndef TEST_BOARD_KBC_STATE_FIXTURE_H
#define TEST_BOARD_KBC_STATE_FIXTURE_H
#include "nxvm-hardware/board-base/machine_board_interface.h"

lib_bool test_board_kbc_aux_enabled(const nxvm_hardware_board_base_state *board);
lib_bool test_board_keyboard_scanning(const nxvm_hardware_board_base_state *board);
lib_i32 test_board_keyboard_repeat_cadence(nxvm_hardware_board_base_state *board,
    lib_u64 initial_ticks, lib_u64 repeat_ticks);
#endif
