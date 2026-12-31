#ifndef IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_TIMING_FIXTURE_H
#define IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_TIMING_FIXTURE_H

#include "../board_board_fixture_interface.h"

#define IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_TIMING_RESET_LINEAR 0xfffffff0u
#define IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_TIMING_OPERAND_LINEAR 0x00001000u

typedef struct ibmpc_hardware_test_board_base_composition_timing_state {
    lib_u64 advanced_ticks;
} ibmpc_hardware_test_board_base_composition_timing_state;

static void ibmpc_hardware_test_board_base_composition_timing_reset(void *opaque)
{
    ibmpc_hardware_test_board_base_composition_timing_state *state = opaque;

    state->advanced_ticks = 0u;
}

static void ibmpc_hardware_test_board_base_composition_timing_advance(void *opaque,
    lib_u64 elapsed_ticks)
{
    ibmpc_hardware_test_board_base_composition_timing_state *state = opaque;

    state->advanced_ticks += elapsed_ticks;
}

/* Each instruction row resets the machine before seeding its own state. */
static lib_i32 ibmpc_hardware_test_board_base_composition_timing_prepare(
    x86_core_base_cpu_profile profile, lib_size operand_bytes,
    x86_core_base_machine_context **out_machine,
    ibmpc_hardware_test_board_base_composition_timing_state *state)
{
    static const x86_core_base_machine_execution_provider provider = {
        ibmpc_hardware_test_board_base_composition_timing_reset,
        ibmpc_hardware_test_board_base_composition_timing_advance
    };
    const ibmpc_hardware_board_base_config config = { .cpu_profile = profile };
    x86_core_base_machine_context *machine = LIB_NULL;

    if (ibmpc_hardware_board_base_create(&config, &machine, LIB_NULL) != LIB_STATUS_OK ||
        ibmpc_hardware_test_board_base_machine_fixture_register_reset_mapping(machine,
            IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_TIMING_RESET_LINEAR,
            0x000ffff0u, 16u) != LIB_STATUS_OK ||
        ibmpc_hardware_test_board_base_machine_fixture_register_reset_mapping(machine,
            IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_TIMING_OPERAND_LINEAR,
            IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_TIMING_OPERAND_LINEAR,
            operand_bytes) != LIB_STATUS_OK ||
        x86_core_base_machine_bind_execution_provider(machine, &provider, state) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK) {
        x86_core_base_machine_destroy(machine);
        return 0;
    }
    *out_machine = machine;
    return 1;
}

#endif
