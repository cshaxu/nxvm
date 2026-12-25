#include "lib/types/scalar_interface.h"
#include "lib/types/file_interface.h"

#include "x86-core-base/machine/debug_interface.h"
#include "x86-core-base/machine/machine_interface.h"
#include "x86-core-base/machine/memory_interface.h"
#include "support/memory_alias_fixture.h"

#define X86_CORE_SOFT_TEST_MACHINE__RESET_LINEAR 0xfffffff0u
#define X86_CORE_SOFT_TEST_MACHINE__RESET_PHYSICAL 0x000ffff0u
#define X86_CORE_SOFT_TEST_MACHINE__RESET_WINDOW 16u
#define X86_CORE_SOFT_TEST_MACHINE__SOURCE 0x0001fffdu
#define X86_CORE_SOFT_TEST_MACHINE__DESTINATION 0x0002fffdu

static lib_i32 x86_core_soft_test_machine__prepare(x86_core_base_cpu_profile profile, x86_core_base_machine_context **out_machine)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = profile,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE,
        .ticks_per_instruction = 1u
    };
    static const lib_u8 reset_jump[] = {0xeau, 0u, 0u, 0u, 0u};
    x86_core_base_machine_context *machine = LIB_NULL;

    if (out_machine == LIB_NULL || x86_core_base_machine_neutral_create(&config, &machine) !=
            LIB_STATUS_OK || x86_core_soft_test_machine_support_fixture_register_reset_mapping(
            machine, X86_CORE_SOFT_TEST_MACHINE__RESET_LINEAR,
            X86_CORE_SOFT_TEST_MACHINE__RESET_PHYSICAL, X86_CORE_SOFT_TEST_MACHINE__RESET_WINDOW) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, X86_CORE_SOFT_TEST_MACHINE__RESET_LINEAR, reset_jump,
            sizeof(reset_jump)) != LIB_STATUS_OK) {
        x86_core_base_machine_destroy(machine);
        return 0;
    }
    *out_machine = machine;
    return 1;
}

int main(void)
{
    static const lib_u8 program[] = {
        /* Distinct physical regions, with all current-element offsets inside
         * their real-mode 64K segment limits. */
        0xb8u, 0u, 0x10u, 0x8eu, 0xd8u,
        0xb8u, 0u, 0x20u, 0x8eu, 0xc0u,
        0x66u, 0xbeu, 0xfdu, 0xffu, 0u, 0u,
        0x66u, 0xbfu, 0xfdu, 0xffu, 0u, 0u,
        0x66u, 0xb9u, 0x03u, 0u, 0u, 0u,
        0xfcu, 0xf3u, 0x67u, 0xa6u, 0xf4u
    };
    static const lib_u8 source[] = {0x11u, 0x22u, 0x33u};
    static const lib_u8 destination[] = {0x11u, 0xffu, 0x33u};
    static const lib_u8 scas_program[] = {
        0xb8u, 0u, 0x10u, 0x8eu, 0xc0u,
        0x66u, 0xbfu, 0xfdu, 0xffu, 0u, 0u,
        0x66u, 0xb9u, 0x03u, 0u, 0u, 0u,
        0xb0u, 0x22u, 0xfcu, 0xf2u, 0x67u, 0xaeu, 0xf4u
    };
    static const lib_u8 scas_bytes[] = {0x11u, 0x22u, 0x33u};
    static const lib_u8 segment_program[] = {
        0xb8u, 0x00u, 0x10u, 0x8eu, 0xd8u,
        0xb8u, 0u, 0x20u, 0x8eu, 0xc0u,
        0x66u, 0xbeu, 0u, 0x10u, 0u, 0u,
        0x66u, 0xbfu, 0xfdu, 0xffu, 0u, 0u,
        0x66u, 0xb9u, 0x01u, 0u, 0u, 0u,
        0xfcu, 0x2eu, 0xf3u, 0x67u, 0xa6u, 0xf4u
    };
    static const lib_u8 segment_source[] = {0x5au};
    static const lib_u8 segment_default[] = {0xeeu};
    static const lib_u8 segment_destination[] = {0x5au};
    const x86_core_base_machine_run_budget budget = {256u, 0u};
    x86_core_base_machine_run_result result;
    x86_core_base_cpu_diagnostic diagnostic;
    x86_core_base_cpu_debug_cpu_snapshot snapshot;
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = !x86_core_soft_test_machine__prepare(X86_CORE_BASE_CPU_PROFILE_80386, &machine);

    if (!failed) {
        failed |= x86_core_base_machine_memory_write(machine, 0u, program, sizeof(program)) !=
                LIB_STATUS_OK || x86_core_base_machine_memory_write(machine, X86_CORE_SOFT_TEST_MACHINE__SOURCE,
                source, sizeof(source)) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(machine, X86_CORE_SOFT_TEST_MACHINE__DESTINATION, destination,
                sizeof(destination)) != LIB_STATUS_OK ||
            x86_core_base_machine_run(machine, budget, &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT ||
            x86_core_base_machine_get_cpu_diagnostic(machine, &diagnostic) != LIB_STATUS_OK ||
            diagnostic.first_fault.valid ||
            x86_core_base_machine_debug_capture_cpu_snapshot(machine,
                X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &snapshot) != LIB_STATUS_OK ||
            snapshot.ecx != 1u ||
            snapshot.esi != 0xffffu ||
            snapshot.edi != 0xffffu ||
            (snapshot.eflags & X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF) != 0u;
    }
    x86_core_base_machine_destroy(machine);
    machine = LIB_NULL;
    if (!failed) {
        failed |= !x86_core_soft_test_machine__prepare(X86_CORE_BASE_CPU_PROFILE_80386, &machine) ||
            x86_core_base_machine_memory_write(machine, 0u, scas_program,
                sizeof(scas_program)) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(machine, X86_CORE_SOFT_TEST_MACHINE__SOURCE, scas_bytes,
                sizeof(scas_bytes)) != LIB_STATUS_OK ||
            x86_core_base_machine_run(machine, budget, &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT ||
            x86_core_base_machine_get_cpu_diagnostic(machine, &diagnostic) != LIB_STATUS_OK ||
            diagnostic.first_fault.valid ||
            x86_core_base_machine_debug_capture_cpu_snapshot(machine,
                X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &snapshot) != LIB_STATUS_OK ||
            snapshot.ecx != 1u ||
            snapshot.edi != 0xffffu ||
            (snapshot.eflags & X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF) == 0u;
    }
    x86_core_base_machine_destroy(machine);
    machine = LIB_NULL;
    if (!failed) {
        failed |= !x86_core_soft_test_machine__prepare(X86_CORE_BASE_CPU_PROFILE_80386, &machine) ||
            x86_core_base_machine_memory_write(machine, 0u, segment_program,
                sizeof(segment_program)) != LIB_STATUS_OK ||
            /* 80386 real mode still limits every segment offset to FFFFh.
             * Keep the CS override inside that architectural bound while
             * retaining a distinct DS default address. */
            x86_core_base_machine_memory_write(machine, 0x00001000u, segment_source,
                sizeof(segment_source)) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(machine, 0x00011000u, segment_default,
                sizeof(segment_default)) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(machine, X86_CORE_SOFT_TEST_MACHINE__DESTINATION, segment_destination,
                sizeof(segment_destination)) != LIB_STATUS_OK ||
            x86_core_base_machine_run(machine, budget, &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT ||
            x86_core_base_machine_get_cpu_diagnostic(machine, &diagnostic) != LIB_STATUS_OK ||
            diagnostic.first_fault.valid ||
            x86_core_base_machine_debug_capture_cpu_snapshot(machine,
                X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &snapshot) != LIB_STATUS_OK ||
            snapshot.ecx != 0u ||
            snapshot.esi != 0x00001001u ||
            snapshot.edi != 0xfffeu ||
            (snapshot.eflags & X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF) == 0u;
    }
    x86_core_base_machine_destroy(machine);
    if (failed) return 1;
    lib_c_printf("%s\n", "REP-STRING:OK");
    return 0;
}
