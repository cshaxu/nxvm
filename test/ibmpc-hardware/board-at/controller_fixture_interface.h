#ifndef IBMPC_HARDWARE_TEST_BOARD_AT_CONTROLLER_FIXTURE_INTERFACE_H
#define IBMPC_HARDWARE_TEST_BOARD_AT_CONTROLLER_FIXTURE_INTERFACE_H
#include "ibmpc-hardware/board-at/kbc_interface.h"
#include "x86-core-base/machine/debug_interface.h"
#include "ibmpc-hardware/chips/keyboard/keyboard_interface.h"

/* Separately compiled assertions remain with Core, AT and Board owners. */
lib_bool ibmpc_hardware_test_board_at_kbc_bat_ready(const ibmpc_hardware_board_at_kbc *kbc);
lib_bool ibmpc_hardware_test_board_at_kbc_construction_rollback(void);
lib_bool ibmpc_hardware_test_board_at_kbc_has_repeat(const ibmpc_hardware_board_at_kbc *kbc);
lib_bool ibmpc_hardware_test_board_at_kbc_cadence_is(ibmpc_hardware_board_at_kbc *kbc, lib_u64 initial, lib_u64 interval);
lib_bool ibmpc_hardware_test_board_at_kbc_repeat_byte(ibmpc_hardware_board_at_kbc *kbc, lib_u8 *byte);
ibmpc_hardware_chips_keyboard_signals ibmpc_hardware_test_board_at_kbc_signals(const ibmpc_hardware_board_at_kbc *kbc);
void ibmpc_hardware_test_board_at_kbc_without_aux(ibmpc_hardware_board_at_kbc *kbc);
void ibmpc_hardware_test_board_at_kbc_set_test_inputs(ibmpc_hardware_board_at_kbc *kbc, lib_u8 inputs);
#endif
