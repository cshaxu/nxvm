#include "lib/types/memory_interface.h"
#include "lib/types/file_interface.h"

#include "x86-core-base/machine/debug_interface.h"
#include "x86-core-base/machine/machine_interface.h"
#include "x86-core-base/machine/memory_interface.h"
#include "support/memory_alias_fixture.h"

#define X86_CORE_SOFT_TEST_MACHINE_REAL_MODE_RESET_LINEAR 0xfffffff0u
#define X86_CORE_SOFT_TEST_MACHINE_REAL_MODE_RESET_PHYSICAL 0x000ffff0u
#define X86_CORE_SOFT_TEST_MACHINE_REAL_MODE_RESET_WINDOW 16u
#define X86_CORE_SOFT_TEST_MACHINE_SOURCE 0x0001fffcu
#define X86_CORE_SOFT_TEST_MACHINE_DESTINATION 0x0002fffcu

static lib_i32 x86_core_soft_test_machine_real_mode_386_prepare(x86_core_base_machine_context **out_machine)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE,
        .ticks_per_instruction = 1u
    };
    static const lib_u8 reset_jump[] = {0xeau, 0x00u, 0x00u, 0x00u, 0x00u};
    x86_core_base_machine_context *machine = LIB_NULL;

    if (out_machine == LIB_NULL || x86_core_base_machine_neutral_create(&config, &machine) !=
            LIB_STATUS_OK || x86_core_soft_test_machine_support_fixture_register_reset_mapping(
            machine, X86_CORE_SOFT_TEST_MACHINE_REAL_MODE_RESET_LINEAR,
            X86_CORE_SOFT_TEST_MACHINE_REAL_MODE_RESET_PHYSICAL, X86_CORE_SOFT_TEST_MACHINE_REAL_MODE_RESET_WINDOW) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, X86_CORE_SOFT_TEST_MACHINE_REAL_MODE_RESET_LINEAR, reset_jump,
            sizeof(reset_jump)) != LIB_STATUS_OK) {
        x86_core_base_machine_destroy(machine);
        return 0;
    }
    *out_machine = machine;
    return 1;
}

lib_i32 main(void)
{
    static const lib_u8 program[] = {
        /* Legal last dword in distinct real-mode segments; 67h preserves
         * the post-transfer 10000h indices without granting a wider limit. */
        0xb8u, 0x00u, 0x10u,
        0x8eu, 0xd8u,
        0xb8u, 0x00u, 0x20u,
        0x8eu, 0xc0u,
        0x66u, 0xbeu, 0xfcu, 0xffu, 0x00u, 0x00u,
        0x66u, 0xbfu, 0xfcu, 0xffu, 0x00u, 0x00u,
        0x66u, 0xb9u, 0x01u, 0x00u, 0x00u, 0x00u,
        0xfcu,
        0xf3u, 0x67u, 0x66u, 0xa5u,
        0xf4u
    };
    static const lib_u8 source[] = {0x41u, 0x42u, 0x43u, 0x44u};
    lib_u8 destination[sizeof(source)] = {0};
    x86_core_base_cpu_state state;
    x86_core_base_cpu_debug_cpu_snapshot snapshot;
    x86_core_base_cpu_diagnostic diagnostic;
    x86_core_base_machine_run_result result;
    const x86_core_base_machine_run_budget budget = {256u, 0u};
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = !x86_core_soft_test_machine_real_mode_386_prepare(&machine);

    if (!failed) {
        failed |= x86_core_base_machine_memory_write(machine, 0u, program,
            sizeof(program)) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(machine, X86_CORE_SOFT_TEST_MACHINE_SOURCE, source,
            sizeof(source)) != LIB_STATUS_OK ||
            x86_core_base_machine_run(machine, budget, &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT ||
            x86_core_base_machine_memory_read(machine, X86_CORE_SOFT_TEST_MACHINE_DESTINATION, destination,
            sizeof(destination)) != LIB_STATUS_OK ||
            x86_core_base_machine_debug_read_cpu(machine, &state) != LIB_STATUS_OK ||
            x86_core_base_machine_debug_capture_cpu_snapshot(machine,
                X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &snapshot) != LIB_STATUS_OK ||
            x86_core_base_machine_get_cpu_diagnostic(machine, &diagnostic) != LIB_STATUS_OK ||
            diagnostic.first_fault.valid ||
            lib_memory_compare(destination, source, sizeof(source)) != 0 ||
            state.eip == 0u || snapshot.esi != 0x10000u ||
            snapshot.edi != 0x10000u || snapshot.ecx != 0u;
    }
    x86_core_base_machine_destroy(machine);
    if (failed) return 1;
    lib_c_printf("REAL-MODE-386-ADDR32:OK\n");
    return 0;
}
