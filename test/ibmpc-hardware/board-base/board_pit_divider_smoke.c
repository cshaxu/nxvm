#include "lib/types/test_interface.h"
#include "lib/types/file_interface.h"
#include "lib/types/scalar_interface.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "ibmpc-hardware/board-base/machine_board_state.h"

typedef struct ibmpc_hardware_test_board_base_pit_divider_probe {
    lib_u32 low_transitions;
    lib_u32 high_transitions;
} ibmpc_hardware_test_board_base_pit_divider_probe;

static void ibmpc_hardware_test_board_base_pit_divider_output(void *opaque, lib_u8 asserted)
{
    ibmpc_hardware_test_board_base_pit_divider_probe *probe = (ibmpc_hardware_test_board_base_pit_divider_probe *)opaque;

    lib_test_assert(probe != LIB_NULL);
    if (asserted) ++probe->high_transitions;
    else ++probe->low_transitions;
}

static void ibmpc_hardware_test_board_base_program_pit_divider(x86_core_base_machine_context *machine,
    ibmpc_hardware_board_base_state *board, lib_u8 control, lib_u16 divisor,
    ibmpc_hardware_test_board_base_pit_divider_probe *probe)
{
    ibmpc_hardware_chips_pit825x_set_output(board->shared_pit, 0u, ibmpc_hardware_test_board_base_pit_divider_output, probe);
    if (x86_core_base_machine_bus_write(machine, 0x43u, control) != LIB_STATUS_OK ||
        x86_core_base_machine_bus_write(machine, 0x40u, divisor & 0xffu) != LIB_STATUS_OK ||
        x86_core_base_machine_bus_write(machine, 0x40u, divisor >> 8u) != LIB_STATUS_OK)
        lib_test_assert(LIB_FALSE);
}

lib_i32 main(void)
{
    const lib_u8 program[8] = { 0x90u, 0x90u, 0x90u, 0x90u,
        0x90u, 0x90u, 0x90u, 0x90u };
    ibmpc_hardware_board_base_config config = { 0 };
    x86_core_base_machine_run_budget four_instruction_budget = { 4u, 0u };
    x86_core_base_machine_run_budget two_instruction_budget = { 2u, 0u };
    x86_core_base_machine_run_result result;
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_board_base_state *board = LIB_NULL;
    ibmpc_hardware_test_board_base_pit_divider_probe probe = { 0u, 0u };
    lib_i32 failed = 0;

    config.ticks_per_instruction = 1u;
    config.cpu_profile = X86_CORE_BASE_CPU_PROFILE_80286;
    config.clock_plan.pit.numerator = 1u;
    config.clock_plan.pit.denominator = 4u;
    failed |= ibmpc_hardware_board_base_create(&config, &machine, &board) != LIB_STATUS_OK;
    if (!failed) {
        const x86_core_base_machine_memory_alias_config alias = {0x00fffff0u, 0x000ffff0u, 15u};
        failed |= x86_core_base_machine_install_memory_aliases(machine, &alias, 1u,
            LIB_FALSE) != LIB_STATUS_OK;
        failed |= x86_core_base_machine_freeze_execution_providers(machine) !=
            LIB_STATUS_OK;
        failed |= x86_core_base_machine_reset(machine) != LIB_STATUS_OK;
        ibmpc_hardware_test_board_base_program_pit_divider(machine, board, 0x34u, 2u, &probe);
        failed |= x86_core_base_machine_memory_write(machine, 0x00fffff0u, program,
            sizeof(program)) != LIB_STATUS_OK;
        failed |= x86_core_base_machine_run(machine, four_instruction_budget, &result) !=
            LIB_STATUS_OK;
        failed |= result.executed != 4u || probe.low_transitions != 1u ||
            probe.high_transitions != 2u;
        failed |= x86_core_base_machine_run(machine, four_instruction_budget, &result) !=
            LIB_STATUS_OK;
        failed |= result.executed != 4u || probe.low_transitions != 3u ||
            probe.high_transitions != 3u;

        /* A cold reset must discard a partial elapsed-to-PIT conversion. */
        failed |= x86_core_base_machine_reset(machine) != LIB_STATUS_OK;
        probe.low_transitions = 0u;
        probe.high_transitions = 0u;
        ibmpc_hardware_test_board_base_program_pit_divider(machine, board, 0x30u, 1u, &probe);
        failed |= x86_core_base_machine_memory_write(machine, 0x00fffff0u, program,
            sizeof(program)) != LIB_STATUS_OK;
        failed |= x86_core_base_machine_run(machine, two_instruction_budget, &result) !=
            LIB_STATUS_OK;
        failed |= result.executed != 2u || probe.high_transitions != 0u;
        failed |= x86_core_base_machine_run(machine, two_instruction_budget, &result) !=
            LIB_STATUS_OK;
        failed |= result.executed != 2u || probe.high_transitions != 1u;

        /* The same reset origin must reproduce the original divider period. */
        failed |= x86_core_base_machine_reset(machine) != LIB_STATUS_OK;
        probe.low_transitions = 0u;
        probe.high_transitions = 0u;
        ibmpc_hardware_test_board_base_program_pit_divider(machine, board, 0x34u, 2u, &probe);
        failed |= x86_core_base_machine_memory_write(machine, 0x00fffff0u, program,
            sizeof(program)) != LIB_STATUS_OK;
        failed |= x86_core_base_machine_run(machine, four_instruction_budget, &result) !=
            LIB_STATUS_OK;
        failed |= result.executed != 4u || probe.low_transitions != 1u ||
            probe.high_transitions != 2u;
        failed |= x86_core_base_machine_run(machine, four_instruction_budget, &result) !=
            LIB_STATUS_OK;
        failed |= result.executed != 4u || probe.low_transitions != 3u ||
            probe.high_transitions != 3u;
    }
    x86_core_base_machine_destroy(machine);
    if (failed) return 1;
    lib_c_printf("PIT-DIVIDER:OK\n");
    return 0;
}
