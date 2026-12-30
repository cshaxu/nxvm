#include "lib/types/file_interface.h"
#include "lib/types/memory_interface.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "board_board_fixture_interface.h"

#define IBMPC_HARDWARE_TEST_BOARD_BASE_CHECKPOINTS 16u

static lib_i32 ibmpc_hardware_test_board_base_timing_checkpoint_run(x86_core_base_machine_context *machine,
    const lib_u8 *program, lib_u8 *statuses)
{
    x86_core_base_machine_run_budget budget = { 1u, 0u };
    x86_core_base_machine_run_result result;
    lib_u32 index;

    if (x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, 0xfffffff0u, program, IBMPC_HARDWARE_TEST_BOARD_BASE_CHECKPOINTS) !=
            LIB_STATUS_OK) {
        lib_c_fprintf(lib_c_stderr, "setup failed\n");
        return 1;
    }
    for (index = 0u; index < IBMPC_HARDWARE_TEST_BOARD_BASE_CHECKPOINTS; ++index) {
        lib_u64 ticks = 3u;
        lib_u64 elapsed = (lib_u64)(index + 1u) * 3u;

        if (x86_core_base_machine_run(machine, budget, &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET || result.executed != 1u ||
            result.ticks != ticks || result.elapsed_ticks != elapsed) {
            lib_c_fprintf(lib_c_stderr,
                "run failed index=%u reason=%d executed=%llu ticks=%llu elapsed=%llu\n",
                index, (lib_i32)result.reason, (unsigned long long)result.executed,
                (unsigned long long)result.ticks,
                (unsigned long long)result.elapsed_ticks);
            return 1;
        }
        statuses[index] = ibmpc_hardware_test_board_base_composition_machine_fixture_read_port(machine, 0x03dau);
    }
    return 0;
}

lib_i32 main(void)
{
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_board_base_config config = { 0 };
    lib_u8 program[IBMPC_HARDWARE_TEST_BOARD_BASE_CHECKPOINTS];
    lib_u8 first[IBMPC_HARDWARE_TEST_BOARD_BASE_CHECKPOINTS];
    lib_u8 second[IBMPC_HARDWARE_TEST_BOARD_BASE_CHECKPOINTS];
    lib_i32 failed = 0;

    config.cpu_profile = X86_CORE_BASE_CPU_PROFILE_80286;
    lib_memory_set(program, 0x90, sizeof(program));
    failed |= ibmpc_hardware_board_base_create(&config, &machine, LIB_NULL) != LIB_STATUS_OK;
    failed |= ibmpc_hardware_test_board_base_machine_fixture_register_reset_mapping(machine, 0xfffffff0u,
        0x000ffff0u, IBMPC_HARDWARE_TEST_BOARD_BASE_CHECKPOINTS) != LIB_STATUS_OK;
    failed |= x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK;
    failed |= ibmpc_hardware_test_board_base_timing_checkpoint_run(machine, program, first);
    failed |= ibmpc_hardware_test_board_base_timing_checkpoint_run(machine, program, second);
    failed |= lib_memory_compare(first, second, sizeof(first)) != 0;

    if (failed) {
        lib_c_fprintf(lib_c_stderr,
            "TIMING-CHECKPOINT:FAIL first=%u,%u,%u,%u,%u,%u,%u "
            "second=%u,%u,%u,%u,%u,%u,%u\n",
            first[0u], first[15u], 0u, 0u, 0u, 0u, 0u,
            second[0u], second[15u], 0u, 0u, 0u, 0u, 0u);
        x86_core_base_machine_destroy(machine);
        return 1;
    }
    x86_core_base_machine_destroy(machine);
    lib_c_printf("TIMING-CHECKPOINT:OK\n");
    return 0;
}
