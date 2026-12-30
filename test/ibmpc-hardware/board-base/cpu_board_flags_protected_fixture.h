#ifndef IBMPC_HARDWARE_TEST_BOARD_BASE_CPU_BOARD_FLAGS_PROTECTED_FIXTURE_H
#define IBMPC_HARDWARE_TEST_BOARD_BASE_CPU_BOARD_FLAGS_PROTECTED_FIXTURE_H

#include "lib/types/memory_interface.h"
#include "cpu_board_limit_fixture.h"

typedef struct ibmpc_hardware_test_board_base_cpu_board_flags_protected_result {
    x86_core_base_cpu_debug_cpu_snapshot before;
    x86_core_base_cpu_debug_cpu_snapshot after;
    x86_core_base_cpu_diagnostic diagnostic;
} ibmpc_hardware_test_board_base_cpu_board_flags_protected_result;

static lib_i32 ibmpc_hardware_test_board_base_cpu_board_flags_protected_run(const lib_u8 *code,
    lib_size bytes, lib_u32 eax, lib_u32 flags,
    ibmpc_hardware_test_board_base_cpu_board_flags_protected_result *out_result)
{
    x86_core_base_machine_context *machine = LIB_NULL;
    x86_core_base_cpu_debug_register_patch patch = {0};
    x86_core_base_machine_run_result result = {0};
    lib_i32 failed = out_result == LIB_NULL ||
        !ibmpc_hardware_test_board_base_cpu_board_limit_prepare(&machine, code, bytes, LIB_TRUE,
            LIB_FALSE);

    if (!failed) {
        lib_memory_set(out_result, 0, sizeof(*out_result));
        patch.mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EAX) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ECX) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EDX) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EBX) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ESP) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EBP) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ESI) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EDI) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EFLAGS);
        patch.values[X86_CORE_BASE_CPU_DEBUG_EAX] = eax;
        patch.values[X86_CORE_BASE_CPU_DEBUG_ECX] = 0x11223344u;
        patch.values[X86_CORE_BASE_CPU_DEBUG_EDX] = 0x55667788u;
        patch.values[X86_CORE_BASE_CPU_DEBUG_EBX] = 0x99aabbccU;
        patch.values[X86_CORE_BASE_CPU_DEBUG_ESP] = 0x8000u;
        patch.values[X86_CORE_BASE_CPU_DEBUG_EBP] = 0x120u;
        patch.values[X86_CORE_BASE_CPU_DEBUG_ESI] = 0x10u;
        patch.values[X86_CORE_BASE_CPU_DEBUG_EDI] = 0x20u;
        patch.values[X86_CORE_BASE_CPU_DEBUG_EFLAGS] = flags;
        failed = x86_core_base_machine_debug_patch_registers(machine, &patch) !=
                LIB_STATUS_OK ||
            x86_core_base_machine_debug_capture_cpu_snapshot(machine,
                X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &out_result->before) !=
                LIB_STATUS_OK ||
            x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){1u,0u},
                &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
            x86_core_base_machine_get_cpu_diagnostic(machine, &out_result->diagnostic) !=
                LIB_STATUS_OK ||
            x86_core_base_machine_debug_capture_cpu_snapshot(machine,
                X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &out_result->after) !=
                LIB_STATUS_OK;
    }
    x86_core_base_machine_destroy(machine);
    return !failed;
}

#endif
