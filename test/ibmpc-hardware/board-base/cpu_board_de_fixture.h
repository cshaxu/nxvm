#ifndef IBMPC_HARDWARE_TEST_BOARD_BASE_CPU_BOARD_DE_FIXTURE_H
#define IBMPC_HARDWARE_TEST_BOARD_BASE_CPU_BOARD_DE_FIXTURE_H

#include "lib/types/scalar_interface.h"
#include "x86-core-base/machine/debug_interface.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"

typedef struct ibmpc_hardware_test_board_base_cpu_board_de_case {
    lib_u8 code[3];
    lib_u8 bytes;
    lib_u32 eax;
    lib_u32 edx;
    lib_u32 ecx;
    lib_u32 flags;
} ibmpc_hardware_test_board_base_cpu_board_de_case;

static lib_i32 ibmpc_hardware_test_board_base_cpu_board_de_delivery(const ibmpc_hardware_test_board_base_cpu_board_de_case *entry)
{
    static const lib_u8 handler[] = {0xf4u};
    const lib_u16 handler_offset = 0x0100u;
    const lib_u16 code_offset = 0x0200u;
    const lib_u16 handler_segment = 0u;
    /* Real-mode exceptions always use the architectural word frame; an
     * operand-size prefix on the faulting DIV/IDIV does not widen it. */
    const lib_u8 frame_width = 2u;
    const ibmpc_hardware_board_base_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE
    };
    x86_core_base_machine_context *machine = LIB_NULL;
    x86_core_base_cpu_debug_register_patch patch = {0};
    x86_core_base_cpu_debug_cpu_snapshot before = {0}, after = {0};
    x86_core_base_cpu_diagnostic diagnostic = {0};
    x86_core_base_machine_run_result result = {0};
    lib_u16 frame16[3] = {0u};
    lib_i32 failed = ibmpc_hardware_board_base_create(&config, &machine, LIB_NULL) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK;

    if (!failed) {
        patch.mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_DS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ES) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_SS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ESP) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EAX) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EDX) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ECX) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EFLAGS);
        patch.values[X86_CORE_BASE_CPU_DEBUG_EIP] = code_offset;
        patch.values[X86_CORE_BASE_CPU_DEBUG_ESP] = 0x8000u;
        patch.values[X86_CORE_BASE_CPU_DEBUG_EAX] = entry->eax;
        patch.values[X86_CORE_BASE_CPU_DEBUG_EDX] = entry->edx;
        patch.values[X86_CORE_BASE_CPU_DEBUG_ECX] = entry->ecx;
        patch.values[X86_CORE_BASE_CPU_DEBUG_EFLAGS] = entry->flags;
        failed = x86_core_base_machine_debug_patch_registers(machine, &patch) !=
                LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(machine, code_offset, entry->code,
                entry->bytes) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(machine, 0u, &handler_offset,
                sizeof(handler_offset)) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(machine, 2u, &handler_segment,
                sizeof(handler_segment)) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(machine, handler_offset, handler,
                sizeof(handler)) != LIB_STATUS_OK ||
            x86_core_base_machine_debug_capture_cpu_snapshot(machine,
                X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &before) != LIB_STATUS_OK ||
            x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){1u,0u},
                &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
            x86_core_base_machine_get_cpu_diagnostic(machine, &diagnostic) !=
                LIB_STATUS_OK ||
            x86_core_base_machine_debug_capture_cpu_snapshot(machine,
                X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &after) != LIB_STATUS_OK ||
            diagnostic.first_fault.valid ||
            !diagnostic.last_delivered_exception.valid ||
            !(diagnostic.last_delivered_exception.exception_mask &
                X86_CORE_BASE_VCPUINS_EXCEPT_DE) ||
            after.eip != handler_offset || after.eax != entry->eax ||
            after.edx != entry->edx || after.ecx != entry->ecx ||
            after.eflags != entry->flags ||
            after.esp != ((before.esp & 0xffff0000u) |
                (lib_u16)(before.esp - 3u * frame_width));
        if (!failed && frame_width == 2u)
            failed = x86_core_base_machine_debug_read_real(machine, 0u,
                (lib_u16)after.esp, frame16, sizeof(frame16)) !=
                LIB_STATUS_OK || frame16[0] != code_offset ||
                frame16[1] != before.cs.selector ||
                frame16[2] != (lib_u16)((before.eflags &
                    ~0xfffc802au) | 0x02u);
    }
    x86_core_base_machine_destroy(machine);
    return !failed;
}

#endif
