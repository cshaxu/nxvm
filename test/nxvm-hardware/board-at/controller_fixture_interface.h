#ifndef TEST_KBC_CONTROLLER_FIXTURE_H
#define TEST_KBC_CONTROLLER_FIXTURE_H
#include "nxvm-hardware/board-at/kbc_interface.h"
#include "x86-core-base/machine/debug_interface.h"
#include "nxvm-hardware/chips/keyboard/keyboard_interface.h"

/* Separately compiled assertions remain with Core, AT and Board owners. */
lib_bool test_kbc_bat_ready(const nxvm_hardware_board_at_kbc *kbc);
lib_bool test_kbc_construction_rollback(void);
lib_bool test_kbc_has_repeat(const nxvm_hardware_board_at_kbc *kbc);
lib_bool test_kbc_cadence_is(nxvm_hardware_board_at_kbc *kbc, lib_u64 initial, lib_u64 interval);
lib_bool test_kbc_repeat_byte(nxvm_hardware_board_at_kbc *kbc, lib_u8 *byte);
x86_keyboard_signals test_kbc_signals(const nxvm_hardware_board_at_kbc *kbc);
lib_bool test_kbc_aux_enabled(const nxvm_hardware_board_at_kbc *kbc);
void test_kbc_without_aux(nxvm_hardware_board_at_kbc *kbc);
void test_kbc_set_test_inputs(nxvm_hardware_board_at_kbc *kbc, lib_u8 inputs);
#endif
