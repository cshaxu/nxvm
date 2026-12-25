#include "lib/types/scalar_interface.h"
#include "lib/types/file_interface.h"

#include "x86-core-base/machine/machine_interface.h"
#include "x86-core-soft/machine/machine.h"
#include "executor_fixture.h"

static lib_i32 x86_core_soft_test_machine_expect_status(lib_status actual, lib_status expected)
{
    return actual == expected ? 0 : 1;
}

static lib_i32 x86_core_soft_test_machine_expect_lifecycle(
    x86_core_base_machine_context *machine,
    x86_core_base_machine_lifecycle expected)
{
    x86_core_base_machine_lifecycle actual;

    if (x86_core_base_machine_get_lifecycle(machine, &actual) != LIB_STATUS_OK) {
        return 1;
    }

    return actual == expected ? 0 : 1;
}

static lib_i32 x86_core_soft_test_machine_instance_owners_are_distinct(void)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 65536u, .cpu_profile = X86_CORE_BASE_CPU_PROFILE_8086
    };
    x86_core_base_machine_context *first = LIB_NULL;
    x86_core_base_machine_context *second = LIB_NULL;
    lib_i32 failed = x86_core_base_machine_neutral_create(&config, &first) != LIB_STATUS_OK ||
        x86_core_base_machine_neutral_create(&config, &second) != LIB_STATUS_OK;

    if (!failed) failed = first == second ||
        first->executor_cpu_execution == second->executor_cpu_execution ||
        first->executor_memory == second->executor_memory ||
        first->executor_port == second->executor_port ||
        x86_core_base_machine_memory_map_storage(first->executor_memory).backing == x86_core_base_machine_memory_map_storage(second->executor_memory).backing;
    x86_core_base_machine_destroy(second);
    x86_core_base_machine_destroy(first);
    return failed;
}

static lib_status x86_core_soft_test_machine_lifecycle_firmware_configure(void *owner,
    x86_core_base_machine_firmware_context *firmware)
{
    (void)owner;
    (void)firmware;
    return LIB_STATUS_OK;
}

static lib_status x86_core_soft_test_machine_lifecycle_firmware_reset(void *owner,
    x86_core_base_machine_firmware_context *firmware)
{
    (void)firmware;
    return *(const lib_bool *)owner ? LIB_STATUS_UNSUPPORTED : LIB_STATUS_OK;
}

static lib_i32 x86_core_soft_test_machine_firmware_reset_failure(void)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 65536u, .cpu_profile = X86_CORE_BASE_CPU_PROFILE_8086
    };
    const x86_core_base_machine_firmware_provider firmware = {
        x86_core_soft_test_machine_lifecycle_firmware_configure, x86_core_soft_test_machine_lifecycle_firmware_reset, LIB_NULL
    };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_bool reject = LIB_FALSE;
    const lib_u8 value = 0x5au;
    lib_u8 observed = 0xffu;
    lib_i32 failed = 1;

    if (x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK ||
        x86_core_base_machine_bind_firmware_provider(machine, &firmware, &reject) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, 0x100u, &value, 1u) != LIB_STATUS_OK) goto done;
    reject = LIB_TRUE;
    failed = x86_core_base_machine_reset(machine) != LIB_STATUS_UNSUPPORTED ||
        x86_core_soft_test_machine_expect_lifecycle(machine, X86_CORE_BASE_MACHINE_INITIALIZED) ||
        x86_core_base_machine_memory_inspect(machine, 0x100u, &observed, 1u) != LIB_STATUS_OK ||
        observed != 0u || x86_core_base_machine_firmware_state(machine->firmware_binding) != X86_CORE_BASE_MACHINE_FIRMWARE_IDLE;
    reject = LIB_FALSE;
    failed |= x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        x86_core_soft_test_machine_expect_lifecycle(machine, X86_CORE_BASE_MACHINE_STOPPED);
done:
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_port_latch_reset(void)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 65536u, .cpu_profile = X86_CORE_BASE_CPU_PROFILE_8086
    };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK;

    if (!failed) failed |= x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK;
    for (lib_size index = 0u; !failed && index < 2u; ++index) {
        machine->port_value = 0xa5a5a5a5u;
        failed |= x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
            machine->port_value != 0u;
    }
    x86_core_base_machine_destroy(machine);
    return failed;
}

lib_i32 main(void)
{
    x86_core_base_machine_context *machine = LIB_NULL;
    x86_core_base_machine_cpu_execution_context *cpu_identity = LIB_NULL;
    x86_core_base_machine_run_budget budget = { 1u, 0u };
    x86_core_base_machine_run_result run_result;
    x86_core_base_cpu_state cpu;
    x86_core_base_machine_observation observation;
    lib_u8 halt = 0xf4u;
    lib_i32 result = x86_core_soft_test_machine_instance_owners_are_distinct() || x86_core_soft_test_machine_firmware_reset_failure() ||
        x86_core_soft_test_machine_port_latch_reset();

    result |= x86_core_soft_test_machine_expect_status(x86_core_soft_test_machine_create_executor(16u * 1024u * 1024u, &machine),
                            LIB_STATUS_OK);
    if (machine == LIB_NULL) return 1;
    cpu_identity = machine->executor_cpu_execution;
    result |= cpu_identity == LIB_NULL;
    result |= x86_core_soft_test_machine_expect_lifecycle(machine, X86_CORE_BASE_MACHINE_INITIALIZED);
    result |= x86_core_soft_test_machine_expect_status(x86_core_base_machine_run(machine, budget, &run_result),
                            LIB_STATUS_INVALID_STATE);

    result |= x86_core_soft_test_machine_expect_status(x86_core_base_machine_freeze_execution_providers(machine),
                            LIB_STATUS_OK);

    result |= x86_core_soft_test_machine_expect_status(x86_core_base_machine_reset(machine), LIB_STATUS_OK);
    result |= machine->executor_cpu_execution != cpu_identity;
    result |= x86_core_soft_test_machine_expect_lifecycle(machine, X86_CORE_BASE_MACHINE_STOPPED);
    result |= x86_core_soft_test_machine_expect_status(x86_core_base_machine_get_cpu_state(machine, &cpu),
                            LIB_STATUS_OK);
    result |= x86_core_soft_test_machine_expect_status(x86_core_base_machine_capture_observation(machine, &observation),
                            LIB_STATUS_OK);
    result |= observation.lifecycle != X86_CORE_BASE_MACHINE_STOPPED ||
              observation.cpu.cs != cpu.cs || observation.cpu.eip != cpu.eip;
    result |= cpu.cs != 0xf000u || cpu.eip != 0x0000fff0u;
    result |= x86_core_soft_test_machine_expect_status(x86_core_base_machine_memory_write(machine, 0xffff0u, &halt, 1u),
                            LIB_STATUS_OK);
    budget.instructions = 0u;
    result |= x86_core_soft_test_machine_expect_status(x86_core_base_machine_run(machine, budget, &run_result),
                            LIB_STATUS_INVALID_ARGUMENT);

    budget.instructions = 1u;
    result |= x86_core_soft_test_machine_expect_status(x86_core_base_machine_run(machine, budget, &run_result),
                            LIB_STATUS_OK);
    result |= run_result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT;
    result |= x86_core_soft_test_machine_expect_lifecycle(machine, X86_CORE_BASE_MACHINE_PAUSED);

    result |= x86_core_soft_test_machine_expect_status(x86_core_base_machine_request_stop(machine),
                            LIB_STATUS_OK);
    result |= x86_core_soft_test_machine_expect_status(x86_core_base_machine_run(machine, budget, &run_result),
                            LIB_STATUS_OK);
    result |= run_result.reason != X86_CORE_BASE_MACHINE_STOP_REQUESTED;
    result |= x86_core_soft_test_machine_expect_lifecycle(machine, X86_CORE_BASE_MACHINE_STOPPED);
    result |= x86_core_soft_test_machine_expect_status(x86_core_base_machine_capture_observation(machine, &observation),
                            LIB_STATUS_OK);
    result |= x86_core_soft_test_machine_expect_lifecycle(machine, X86_CORE_BASE_MACHINE_STOPPED);

    result |= x86_core_soft_test_machine_expect_status(x86_core_base_machine_reset(machine), LIB_STATUS_OK);
    result |= machine->executor_cpu_execution != cpu_identity;
    result |= x86_core_soft_test_machine_expect_status(x86_core_base_machine_report_fault(machine, 0x1234u),
                            LIB_STATUS_OK);
    result |= x86_core_soft_test_machine_expect_lifecycle(machine, X86_CORE_BASE_MACHINE_FAULTED);
    result |= x86_core_soft_test_machine_expect_status(x86_core_base_machine_capture_observation(machine, &observation),
                            LIB_STATUS_OK);
    result |= x86_core_soft_test_machine_expect_status(x86_core_base_machine_run(machine, budget, &run_result),
                            LIB_STATUS_INTERNAL_ERROR);
    result |= run_result.reason != X86_CORE_BASE_MACHINE_STOP_FAULT ||
              run_result.detail != 0x1234u ||
              run_result.linear_pc != 0xfffffff0u;

    x86_core_base_machine_destroy(machine);
    if (result != 0) {
        return 1;
    }

    lib_c_printf("LIFECYCLE:OK\n");
    return 0;
}
