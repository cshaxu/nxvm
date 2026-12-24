#include "kbc_state_fixture_interface.h"
#include "nxvm-hardware/board-base/machine_board_state.h"
#include "../../board-at/support/state_fixture_interface.h"

lib_i32 nxvm_hardware_test_board_base_support_keyboard_repeat_cadence(nxvm_hardware_board_base_state *board,
    lib_u64 initial_ticks, lib_u64 repeat_ticks)
{
    return nxvm_hardware_test_board_at_support_keyboard_repeat_cadence(board->shared_kbc, initial_ticks, repeat_ticks);
}

lib_bool nxvm_hardware_test_board_base_support_kbc_aux_enabled(const nxvm_hardware_board_base_state *board)
{
    return nxvm_hardware_test_board_at_support_kbc_aux_enabled(board->shared_kbc);
}

lib_bool nxvm_hardware_test_board_base_support_keyboard_scanning(const nxvm_hardware_board_base_state *board)
{
    return nxvm_hardware_test_board_at_support_keyboard_scanning(board->shared_kbc);
}
