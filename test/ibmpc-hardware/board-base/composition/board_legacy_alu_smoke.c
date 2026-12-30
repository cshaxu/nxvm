#include "lib/types/file_interface.h"
#include "x86-core-base/machine/debug_interface.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
static lib_u16 ibmpc_hardware_test_board_base_composition_legacy_alu_real_flags_known_mask(
    x86_core_base_cpu_profile profile)
{
    return profile < X86_CORE_BASE_CPU_PROFILE_80286 ? 0x0fd5u : 0x7fd5u;
}

static lib_i32 ibmpc_hardware_test_board_base_composition_legacy_alu_divide_error_delivery(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186
    };
    static const lib_u8 code[] = {0xf6u, 0xf1u};
    static const lib_u8 handler[] = {0xf4u};
    const lib_u16 code_offset = 0x0200u, handler_offset = 0x0100u;
    lib_u8 index;

    for (index = 0u; index < sizeof(profiles) / sizeof(profiles[0]);
        ++index) {
        const ibmpc_hardware_board_base_config config = {
            .memory_bytes = (2u * 1024u * 1024u),
            .cpu_profile = profiles[index],
            .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE
        };
        x86_core_base_machine_context *machine = LIB_NULL;
        x86_core_base_cpu_debug_register_patch patch = {0};
        x86_core_base_cpu_debug_cpu_snapshot before = {0}, after = {0};
        x86_core_base_cpu_diagnostic diagnostic = {0};
        x86_core_base_machine_run_result result = {0};
        lib_u16 frame[3] = {0};
        lib_u16 known = ibmpc_hardware_test_board_base_composition_legacy_alu_real_flags_known_mask(profiles[index]);
        lib_i32 failed = ibmpc_hardware_board_base_create(&config, &machine, LIB_NULL) !=
                LIB_STATUS_OK ||
            x86_core_base_machine_freeze_execution_providers(machine) !=
                LIB_STATUS_OK ||
            x86_core_base_machine_reset(machine) != LIB_STATUS_OK;

        if (!failed) {
            patch.mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
                X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_DS) |
                X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ES) |
                X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_SS) |
                X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EAX) |
                X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ECX) |
                X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EDX) |
                X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ESP) |
                X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EFLAGS) |
                X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP);
            patch.values[X86_CORE_BASE_CPU_DEBUG_EAX] = 5u;
            patch.values[X86_CORE_BASE_CPU_DEBUG_EDX] = 0xaabbccddu;
            patch.values[X86_CORE_BASE_CPU_DEBUG_ESP] = 0x00008000u;
            patch.values[X86_CORE_BASE_CPU_DEBUG_EFLAGS] = X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF |
                X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_DF;
            patch.values[X86_CORE_BASE_CPU_DEBUG_EIP] = code_offset;
            failed = x86_core_base_machine_debug_patch_registers(machine, &patch) !=
                    LIB_STATUS_OK ||
                x86_core_base_machine_memory_write(machine, code_offset, code,
                    sizeof(code)) != LIB_STATUS_OK ||
                x86_core_base_machine_memory_write(machine, 0u, &handler_offset,
                    sizeof(handler_offset)) != LIB_STATUS_OK ||
                x86_core_base_machine_memory_write(machine, handler_offset, handler,
                    sizeof(handler)) != LIB_STATUS_OK ||
                x86_core_base_machine_debug_capture_cpu_snapshot(machine,
                    X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &before) !=
                    LIB_STATUS_OK ||
                x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){1u, 0u},
                    &result) != LIB_STATUS_OK ||
                result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
                x86_core_base_machine_get_cpu_diagnostic(machine, &diagnostic) !=
                    LIB_STATUS_OK ||
                x86_core_base_machine_debug_capture_cpu_snapshot(machine,
                    X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &after) !=
                    LIB_STATUS_OK ||
                diagnostic.first_fault.valid ||
                !diagnostic.last_delivered_exception.valid ||
                !(((diagnostic.last_delivered_exception.exception_mask) & (X86_CORE_BASE_VCPUINS_EXCEPT_DE)) != 0u) ||
                after.eip != handler_offset || after.eax != before.eax ||
                after.ecx != before.ecx || after.edx != before.edx ||
                after.eflags !=
                    (before.eflags & ~(X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_TF)) ||
                after.esp != ((before.esp & 0xffff0000u) |
                    (lib_u16)(before.esp - 6u)) ||
                x86_core_base_machine_memory_read(machine,
                    after.ss.base + (lib_u16)after.esp, frame,
                    sizeof(frame)) != LIB_STATUS_OK ||
                frame[0] != code_offset + (profiles[index] ==
                    X86_CORE_BASE_CPU_PROFILE_8086 ? sizeof(code) : 0u) ||
                frame[1] != before.cs.selector ||
                (frame[2] & known) !=
                    ((((lib_u16)(before.eflags & ~0xfffc802au)) |
                        0x02u) & known);
        }
        x86_core_base_machine_destroy(machine);
        if (failed) return 0;
    }
    return 1;
}

int main(void)
{
    if (!ibmpc_hardware_test_board_base_composition_legacy_alu_divide_error_delivery()) return 1;
    lib_c_printf("LEGACY-ALU-DIVIDE-BOARD:OK\n");
    return 0;
}
