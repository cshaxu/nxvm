#include "lib/types/scalar_interface.h"
#ifndef NXVM_HARDWARE_TEST_BOARD_BASE_EXECUTOR_FIXTURE_H
#define NXVM_HARDWARE_TEST_BOARD_BASE_EXECUTOR_FIXTURE_H

#include "nxvm-hardware/board-base/machine_board_interface.h"

static lib_status nxvm_hardware_test_board_base_create_executor(
    lib_size memory_bytes,
    x86_core_base_machine_context **out_machine)
{
    nxvm_hardware_board_base_config config = { .memory_bytes = memory_bytes };
    lib_status status;

    status = nxvm_hardware_board_base_create(&config, out_machine, LIB_NULL);
    if (status != LIB_STATUS_OK) {
        x86_core_base_machine_destroy(*out_machine);
        *out_machine = LIB_NULL;
    }
    return status;
}

#endif
