#ifndef NXVM_HARDWARE_TEST_BOARD_AT_CONTROLLER_FIXTURE_INTERFACE_H
#define NXVM_HARDWARE_TEST_BOARD_AT_CONTROLLER_FIXTURE_INTERFACE_H
#include "nxvm-hardware/board-at/kbc_interface.h"
#include "x86-core-base/machine/debug_interface.h"
#include "nxvm-hardware/chips/keyboard/keyboard_interface.h"

/* Separately compiled assertions remain with Core, AT and Board owners. */
lib_bool nxvm_hardware_test_board_at_kbc_bat_ready(const nxvm_hardware_board_at_kbc *kbc);
lib_bool nxvm_hardware_test_board_at_kbc_construction_rollback(void);
lib_bool nxvm_hardware_test_board_at_kbc_has_repeat(const nxvm_hardware_board_at_kbc *kbc);
lib_bool nxvm_hardware_test_board_at_kbc_cadence_is(nxvm_hardware_board_at_kbc *kbc, lib_u64 initial, lib_u64 interval);
lib_bool nxvm_hardware_test_board_at_kbc_repeat_byte(nxvm_hardware_board_at_kbc *kbc, lib_u8 *byte);
nxvm_hardware_chips_keyboard_signals nxvm_hardware_test_board_at_kbc_signals(const nxvm_hardware_board_at_kbc *kbc);
void nxvm_hardware_test_board_at_kbc_without_aux(nxvm_hardware_board_at_kbc *kbc);
void nxvm_hardware_test_board_at_kbc_set_test_inputs(nxvm_hardware_board_at_kbc *kbc, lib_u8 inputs);
#endif
