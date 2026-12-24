#ifndef TEST_BOARD_ABSENT_MEMORY_FIXTURE_H
#define TEST_BOARD_ABSENT_MEMORY_FIXTURE_H
#include "nxvm-hardware/board-base/machine_board_interface.h"

lib_bool test_board_absent_memory_is_configured(nxvm_hardware_board_base_state *board);
lib_status test_board_absent_memory_registration_failure(nxvm_hardware_board_base_state *board,
    const nxvm_hardware_board_base_absent_memory_config *config, lib_size *out_attempts);
#endif
