#include "lib/types/scalar_interface.h"
#include "lib/types/file_interface.h"

#include "x86-core-base/machine/machine_interface.h"
#include "support/memory_alias_fixture.h"

static lib_i32 x86_core_soft_test_machine_run_case(x86_core_base_cpu_profile profile)
{
    static const lib_u8 program[] = { 0xcdu, 0xf0u };
    static const lib_u8 ivt_entry[] = { 0x00u, 0x01u, 0x00u, 0x00u };
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = profile,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE
    };
    x86_core_base_machine_run_budget budget = { 1u, 0u };
    x86_core_base_machine_run_result result;
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = 0;

    if (x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK) {
        failed = 1;
        goto fail;
    }
    if (x86_core_soft_test_machine_support_fixture_register_reset_mapping(machine, 0xfffffff0u,
            0x000ffff0u, sizeof(program)) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, 0xfffffff0u, program,
            sizeof(program)) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, 0x03c0u, ivt_entry,
            sizeof(ivt_entry)) != LIB_STATUS_OK ||
        x86_core_base_machine_run(machine, budget, &result) != LIB_STATUS_OK ||
        result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET || result.executed != 1u ||
        result.linear_pc != 0x00000100u) {
        failed = 1;
    }

fail:
    x86_core_base_machine_destroy(machine);
    return failed;
}

lib_i32 main(void)
{
    lib_i32 failed = 0;

    failed |= x86_core_soft_test_machine_run_case(X86_CORE_BASE_CPU_PROFILE_8086);
    failed |= x86_core_soft_test_machine_run_case(X86_CORE_BASE_CPU_PROFILE_80386);
    if (failed) return 1;
    lib_c_printf("CPU-INT-IVT:OK\n");
    return 0;
}
