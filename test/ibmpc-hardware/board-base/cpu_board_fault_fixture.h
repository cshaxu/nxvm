#ifndef IBMPC_HARDWARE_TEST_BOARD_BASE_CPU_BOARD_FAULT_FIXTURE_H
#define IBMPC_HARDWARE_TEST_BOARD_BASE_CPU_BOARD_FAULT_FIXTURE_H

#include "lib/types/scalar_interface.h"
#include "x86-core-base/machine/debug_interface.h"
#include "x86-core-base/machine/machine_interface.h"
#include "cpu_board_limit_fixture.h"

typedef struct ibmpc_hardware_test_board_base_cpu_board_fault_case {
    lib_u8 code[6];
    lib_u8 bytes;
    lib_bool writable;
    lib_bool out_of_limit;
    lib_u16 memory;
    lib_u32 eax;
    lib_u32 edx;
    lib_u32 flags;
} ibmpc_hardware_test_board_base_cpu_board_fault_case;

static lib_i32 ibmpc_hardware_test_board_base_cpu_board_faults(const ibmpc_hardware_test_board_base_cpu_board_fault_case *cases,
    lib_size count)
{
    for (lib_size index = 0u; index < count; ++index) {
        const ibmpc_hardware_test_board_base_cpu_board_fault_case *entry = &cases[index];
        x86_core_base_machine_context *machine = LIB_NULL;
        x86_core_base_cpu_debug_cpu_snapshot after = {0};
        x86_core_base_machine_run_result result = {0};
        x86_core_base_cpu_debug_register_patch patch = {0};
        lib_u16 observed = 0u;
        lib_i32 failed = !ibmpc_hardware_test_board_base_cpu_board_limit_prepare(&machine, entry->code,
            entry->bytes, entry->writable, entry->out_of_limit);

        if (!failed) {
            patch.mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EAX) |
                X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EDX) |
                X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EFLAGS);
            patch.values[X86_CORE_BASE_CPU_DEBUG_EAX] = entry->eax;
            patch.values[X86_CORE_BASE_CPU_DEBUG_EDX] = entry->edx;
            patch.values[X86_CORE_BASE_CPU_DEBUG_EFLAGS] = entry->flags;
            failed = x86_core_base_machine_debug_patch_registers(machine, &patch) !=
                    LIB_STATUS_OK ||
                x86_core_base_machine_memory_write(machine, 0x3010u, &entry->memory,
                    sizeof(entry->memory)) != LIB_STATUS_OK ||
                !ibmpc_hardware_test_board_base_machine_fixture_shutdown_wait(x86_core_base_machine_run(machine,
                    (x86_core_base_machine_run_budget){1u,0u}, &result), &result) ||
                x86_core_base_machine_debug_capture_cpu_snapshot(machine,
                    X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &after) != LIB_STATUS_OK ||
                x86_core_base_machine_debug_read_real(machine, 0x0301u, 0u,
                    &observed, sizeof(observed)) != LIB_STATUS_OK ||
                observed != entry->memory || after.eax != entry->eax ||
                after.edx != entry->edx || after.eflags != entry->flags ||
                after.eip != 0u;
        }
        x86_core_base_machine_destroy(machine);
        if (failed) return 0;
    }
    return 1;
}

#endif
