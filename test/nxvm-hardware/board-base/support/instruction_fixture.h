#ifndef NXVM_HARDWARE_TEST_BOARD_BASE_SUPPORT_INSTRUCTION_FIXTURE_H
#define NXVM_HARDWARE_TEST_BOARD_BASE_SUPPORT_INSTRUCTION_FIXTURE_H

#include "lib/types/scalar_interface.h"
#include "x86-core-base/machine/debug_interface.h"
#include "nxvm-hardware/board-base/machine_board_interface.h"

typedef struct nxvm_hardware_test_board_base_support_instruction {
    x86_core_base_machine_context *machine;
    nxvm_hardware_board_base_state *board;
} nxvm_hardware_test_board_base_support_instruction;

lib_bool nxvm_hardware_test_board_base_support_instruction_prepare(
    x86_core_base_cpu_profile profile, nxvm_hardware_test_board_base_support_instruction *state);
lib_status nxvm_hardware_test_board_base_support_instruction_seed(
    nxvm_hardware_test_board_base_support_instruction *state, lib_u32 esp, lib_u32 eax);
lib_bool nxvm_hardware_test_board_base_support_instruction_prepare_far_load(nxvm_hardware_test_board_base_support_instruction *state);
lib_bool nxvm_hardware_test_board_base_support_instruction_boot_protected(
    nxvm_hardware_test_board_base_support_instruction *state, lib_u8 limit_segment,
    lib_u16 limit, lib_bool expdown);
lib_bool nxvm_hardware_test_board_base_support_instruction_segments_same(
    const x86_core_base_cpu_debug_cpu_snapshot *before,
    const x86_core_base_cpu_debug_cpu_snapshot *after);

#endif
