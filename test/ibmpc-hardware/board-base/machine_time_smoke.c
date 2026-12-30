#include "lib/types/scalar_interface.h"
#include "lib/types/file_interface.h"

#include "composition/composition_fixture_interface.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "board_board_fixture_interface.h"

static lib_i32 ibmpc_hardware_test_board_base_machine_time_rejects(const ibmpc_hardware_board_base_config *config)
{
    /* This non-owned sentinel proves that rejection clears the output. */
    x86_core_base_machine_context *sentinel = (x86_core_base_machine_context *)config;
    x86_core_base_machine_context *rejected = sentinel;
    lib_status status = ibmpc_hardware_board_base_create(config, &rejected, LIB_NULL);
    lib_i32 failed = status != LIB_STATUS_INVALID_ARGUMENT || rejected != LIB_NULL;

    if (rejected != LIB_NULL && rejected != sentinel) x86_core_base_machine_destroy(rejected);
    return failed;
}

lib_i32 main(void)
{
    ibmpc_hardware_board_base_config config = { 0 };
    x86_core_base_machine_run_budget budget = { 2u, 0u };
    x86_core_base_machine_run_result result;
    x86_core_base_machine_observation observation;
    x86_core_base_machine_time_observation time_observation;
    x86_core_base_machine_context *machine = LIB_NULL;
    const lib_u8 nop = 0x90u;
    lib_u64 elapsed = 0u;
    lib_i32 failed = 1;

    config.ticks_per_instruction = 3u;
    config.cpu_profile = X86_CORE_BASE_CPU_PROFILE_80286;
    config.time_axis = (x86_core_base_machine_time_axis) {
        X86_CORE_BASE_MACHINE_TIME_AXIS_VERIFIED_PHYSICAL, 8000000u };
    {
        ibmpc_hardware_board_base_config invalid = config;
        invalid.time_axis.ticks_per_second = 0u;
        if (ibmpc_hardware_test_board_base_machine_time_rejects(&invalid)) goto done;
        invalid = config;
        invalid.time_axis.kind = (x86_core_base_machine_time_axis_kind)3;
        if (ibmpc_hardware_test_board_base_machine_time_rejects(&invalid)) goto done;
        invalid = config;
        invalid.time_axis = (x86_core_base_machine_time_axis) {
            X86_CORE_BASE_MACHINE_TIME_AXIS_UNQUALIFIED, 0u };
        invalid.retirement_time_contract = X86_CORE_BASE_MACHINE_RETIREMENT_TIME_PHYSICAL;
        if (ibmpc_hardware_test_board_base_machine_time_rejects(&invalid)) goto done;
        invalid = config;
        invalid.time_axis = (x86_core_base_machine_time_axis) {
            X86_CORE_BASE_MACHINE_TIME_AXIS_MACRO_PROPORTIONAL, 8000000u };
        invalid.retirement_time_contract = X86_CORE_BASE_MACHINE_RETIREMENT_TIME_PHYSICAL;
        if (ibmpc_hardware_test_board_base_machine_time_rejects(&invalid)) goto done;
    }
    if (ibmpc_hardware_board_base_create(&config, &machine, LIB_NULL) != LIB_STATUS_OK ||
        machine == LIB_NULL || ibmpc_hardware_test_board_base_machine_fixture_register_reset_mapping(machine,
        0xfffffff0u, 0x000ffff0u, 16u) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_get_elapsed_ticks(machine, &elapsed) != LIB_STATUS_OK ||
        elapsed != 0u ||
        x86_core_base_machine_capture_time_observation(machine, &time_observation) !=
        LIB_STATUS_OK || time_observation.elapsed_ticks != 0u ||
        time_observation.next_deadline_tick != 0u ||
        time_observation.next_deadline_valid || !time_observation.pacing_time_available ||
        time_observation.progress_disposition != X86_CORE_BASE_MACHINE_TIME_PROGRESS_IDLE ||
        time_observation.pacing_ticks_per_second != 8000000u ||
        !time_observation.physical_time_available ||
        time_observation.physical_ticks_per_second != 8000000u ||
        x86_core_base_machine_memory_write(machine, 0xfffffff0u, &nop, sizeof(nop)) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, 0xfffffff1u, &nop, sizeof(nop)) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, 0xfffffff2u, &nop, sizeof(nop)) != LIB_STATUS_OK ||
        x86_core_base_machine_run(machine, budget, &result) != LIB_STATUS_OK ||
        result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET || result.executed != 2u ||
        result.ticks != 6u || result.elapsed_ticks != 6u ||
        x86_core_base_machine_capture_observation(machine, &observation) != LIB_STATUS_OK ||
        observation.elapsed_ticks != 6u ||
        x86_core_base_machine_capture_time_observation(machine, &time_observation) !=
        LIB_STATUS_OK || time_observation.elapsed_ticks != 6u ||
        time_observation.next_deadline_tick != 0u ||
        time_observation.next_deadline_valid ||
        time_observation.progress_disposition != X86_CORE_BASE_MACHINE_TIME_PROGRESS_IDLE) goto done;
    budget.instructions = 1u;
    budget.ticks = 28u;
    if (x86_core_base_machine_run(machine, budget, &result) != LIB_STATUS_OK ||
        result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET || result.executed != 1u ||
        result.ticks != 3u || result.elapsed_ticks != 9u ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_get_elapsed_ticks(machine, &elapsed) != LIB_STATUS_OK ||
        elapsed != 0u ||
        x86_core_base_machine_capture_time_observation(machine, &time_observation) !=
        LIB_STATUS_OK || time_observation.elapsed_ticks != 0u ||
        time_observation.next_deadline_tick != 0u ||
        time_observation.next_deadline_valid ||
        time_observation.progress_disposition != X86_CORE_BASE_MACHINE_TIME_PROGRESS_IDLE) goto done;
    failed = 0;
done:
    x86_core_base_machine_destroy(machine);
    if (failed) return 1;
    lib_c_printf("TIME:OK\n");
    return 0;
}
