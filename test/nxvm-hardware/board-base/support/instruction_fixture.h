#ifndef TEST_NXVM_BOARD_BASE_SUPPORT_INSTRUCTION_FIXTURE_H
#define TEST_NXVM_BOARD_BASE_SUPPORT_INSTRUCTION_FIXTURE_H

#include "lib/types/scalar_interface.h"
#include "x86-core-base/machine/debug_interface.h"
#include "nxvm-hardware/board-base/machine_board_interface.h"

typedef struct test_board_instruction {
    x86_core_machine *machine;
    nxvm_hardware_board_base_state *board;
} test_board_instruction;

lib_bool test_board_instruction_prepare(
    x86_core_cpu_profile profile, test_board_instruction *state);
lib_status test_board_instruction_seed(
    test_board_instruction *state, lib_u32 esp, lib_u32 eax);
lib_bool test_board_instruction_prepare_far_load(test_board_instruction *state);
lib_bool test_board_instruction_boot_protected(
    test_board_instruction *state, lib_u8 limit_segment,
    lib_u16 limit, lib_bool expdown);
lib_bool test_board_instruction_segments_same(
    const x86_core_cpu_debug_cpu_snapshot *before,
    const x86_core_cpu_debug_cpu_snapshot *after);

#endif
