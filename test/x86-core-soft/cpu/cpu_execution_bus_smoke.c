#include "lib/types/memory_interface.h"
#include "support/cpu_bus_fixture.h"
#include "lib/types/file_interface.h"

typedef struct x86_core_soft_test_cpu_bus_reset_case {
    x86_core_base_cpu_profile profile;
    lib_u32 code_base;
    lib_u32 first_fetch;
} x86_core_soft_test_cpu_bus_reset_case;

static lib_i32 x86_core_soft_test_cpu_bus_cases(const x86_core_soft_test_cpu_bus_reset_case *reset)
{
    x86_core_soft_test_cpu_support_bus_fixture fixture;
    x86_core_soft_cpu_instruction_lexeme lexeme;
    lib_u8 value = 0x5au;
    lib_u32 expected_address = reset->profile <= X86_CORE_BASE_CPU_PROFILE_80186 ?
        0x00023456u : reset->profile == X86_CORE_BASE_CPU_PROFILE_80286 ?
        0x00223456u : 0x01223456u;

    x86_core_soft_test_cpu_support_bus_prepare(&fixture, reset->profile);
    if (x86_core_soft_cpu_write_linear(&fixture.execution, 0x01223456u, &value, 1u) ||
        fixture.last_address != expected_address) return 1;
    value = 0u;
    if (x86_core_soft_cpu_read_linear(&fixture.execution, 0x01223456u, &value, 1u) ||
        fixture.last_address != expected_address || value != 0x5au) return 1;
    fixture.memory[0x100u] = 0x90u;
    if (!x86_core_soft_cpu_execution_preview_lexeme(&fixture.execution, &lexeme) ||
        fixture.observations == 0u || fixture.cpu.data.eip != 0x100u ||
        fixture.completions != 0u || fixture.instruction_count != 0u) return 1;

    /* The retained IN differs from the backing NOP. Only a sequential
     * preview may use it, and a missing operand must be fetched at PC+1. */
    fixture.observations = 0u;
    fixture.execution.prefetch_valid = LIB_TRUE;
    fixture.execution.prefetch_expected_valid = LIB_TRUE;
    fixture.execution.prefetch_expected_linear = 0x100u;
    fixture.execution.prefetch_linear = 0xffu;
    fixture.execution.prefetch_count = 3u;
    fixture.execution.prefetch_bytes[1] = 0xe4u;
    fixture.execution.prefetch_bytes[2] = 0x61u;
    if (!x86_core_soft_cpu_execution_preview_lexeme(&fixture.execution, &lexeme) ||
        lexeme.byte_count != 2u || fixture.observations != 0u) return 1;
    fixture.execution.prefetch_count = 2u;
    if (!x86_core_soft_cpu_execution_preview_lexeme(&fixture.execution, &lexeme) ||
        lexeme.byte_count != 2u || fixture.last_address != 0x101u ||
        fixture.execution.prefetch_count != 2u) return 1;
    fixture.execution.prefetch_expected_linear = 0x102u;
    if (!x86_core_soft_cpu_execution_preview_lexeme(&fixture.execution, &lexeme) ||
        lexeme.byte_count != 1u || fixture.last_address != 0x100u ||
        fixture.execution.prefetch_bytes[1] != 0xe4u) return 1;

    x86_core_soft_cpu_state_reset(&fixture.execution);
    if (fixture.cpu.data.cs.base != reset->code_base ||
        fixture.cpu.data.cs.limit != 0xffffu) return 1;
    fixture.memory[reset->first_fetch % sizeof(fixture.memory)] = 0x90u;
    if (!x86_core_soft_cpu_execution_preview_lexeme(&fixture.execution, &lexeme) ||
        (fixture.reset_fetches != 0u) !=
            (reset->profile >= X86_CORE_BASE_CPU_PROFILE_80286)) return 1;
    x86_core_soft_cpu_execution_refresh(&fixture.execution);
    if (fixture.faults != 0u || fixture.cpu.data.cs.base != reset->code_base ||
        fixture.instruction.point.cs_base + fixture.instruction.point.eip !=
            reset->first_fetch ||
        fixture.cpu.data.eip != (reset->profile <= X86_CORE_BASE_CPU_PROFILE_80186 ?
            1u : 0xfff1u)) return 1;

    /* A synchronous write observer sees the consumed operand's PC, not the
     * previous instruction or its entry PC. The copy outlives this callback. */
    x86_core_soft_test_cpu_support_bus_prepare(&fixture, reset->profile);
    fixture.memory[0x100u] = 0xa3u;
    fixture.memory[0x101u] = 0x00u;
    fixture.memory[0x102u] = 0x04u;
    x86_core_soft_cpu_execution_refresh(&fixture.execution);
    if (fixture.writes == 0u || fixture.write_cpu.cs != 0u ||
        fixture.write_cpu.cs_base != 0u || fixture.write_cpu.eip != 0x103u ||
        fixture.memory[0x400u] != 0x10u || fixture.memory[0x401u] != 0x32u ||
        fixture.instructions.data.except != 0u) return 1;
    fixture.cpu.data.eip = 0x200u;
    if (fixture.write_cpu.eip != 0x103u) return 1;

    for (lib_u8 bytes = 1u; bytes <= 4u; bytes *= 2u) {
        if (bytes == 4u && reset->profile < X86_CORE_BASE_CPU_PROFILE_80386) continue;
        for (lib_u8 write = 0u; write < 2u; ++write) {
            lib_u32 offset = 0x100u;
            lib_u32 mask = bytes == 1u ? 0xffu : bytes == 2u ? 0xffffu : LIB_UINT32_MAX;

            x86_core_soft_test_cpu_support_bus_prepare(&fixture, reset->profile);
            if (bytes == 4u) fixture.memory[offset++] = 0x66u;
            fixture.memory[offset] = write ? (bytes == 1u ? 0xeeu : 0xefu) :
                (bytes == 1u ? 0xecu : 0xedu);
            x86_core_soft_cpu_execution_refresh(&fixture.execution);
            if (fixture.failed || fixture.port_active || fixture.completions != 1u ||
                fixture.instructions.data.except != 0u ||
                (write && fixture.port_value != (0x76543210u & mask))) return 1;
            if (fixture.instruction_count != 1u ||
                fixture.instruction.point.eip != 0x100u ||
                fixture.instruction.eax != 0x76543210u ||
                fixture.instruction.dx != 0x1234u) return 1;
            {
                x86_core_soft_cpu_instruction_observation retired;

                x86_core_soft_cpu_execution_copy_observation(&fixture.execution, &retired);
                if (retired.point.eip != offset + 1u ||
                    retired.old_eip != 0x100u ||
                    retired.operand_size_32 != (bytes == 4u) ||
                    retired.point.byte_count != (reset->profile == X86_CORE_BASE_CPU_PROFILE_8088 ?
                        4u : X86_CORE_BASE_CPU_DIAGNOSTIC_BYTES) ||
                    retired.point.bytes[offset - 0x100u] != fixture.memory[offset] ||
                    retired.eax != fixture.cpu.data.eax) return 1;
            }

            /* A rejected transfer must not publish an operand or completion. */
            x86_core_soft_test_cpu_support_bus_prepare(&fixture, reset->profile);
            if (bytes == 4u) fixture.memory[0x100u] = 0x66u;
            fixture.memory[offset] = write ? (bytes == 1u ? 0xeeu : 0xefu) :
                (bytes == 1u ? 0xecu : 0xedu);
            fixture.fail_port = LIB_TRUE;
            x86_core_soft_cpu_execution_refresh(&fixture.execution);
            if (fixture.failed || fixture.port_active || fixture.completions != 0u ||
                fixture.instructions.data.except != X86_CORE_BASE_VCPUINS_EXCEPT_CE ||
                fixture.cpu.data.eax != 0x76543210u ||
                fixture.port_value != 0x12345678u) return 1;
            if (fixture.faults != 1u || !fixture.fault.valid ||
                fixture.fault.exception_mask != X86_CORE_BASE_VCPUINS_EXCEPT_CE ||
                fixture.fault.exception_code != 0x1234u ||
                fixture.fault.point.cs != 0u || fixture.fault.point.eip != 0x100u ||
                fixture.fault.eax != 0x76543210u) return 1;
            fixture.cpu.data.eax = 0u;
            if (fixture.fault.eax != 0x76543210u) return 1;
        }
    }
    x86_core_soft_test_cpu_support_bus_prepare(&fixture, reset->profile);
    fixture.memory[0x100u] = 0x90u;
    fixture.memory[0xc1u] = 0x02u;
    fixture.cpu.data.eflags |= X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF;
    fixture.interrupt = LIB_TRUE;
    x86_core_soft_cpu_execution_refresh(&fixture.execution);
    if (fixture.acknowledgements != 1u || fixture.cpu.data.eip != 0x200u ||
        fixture.cpu.data.sp != 0x6fau || fixture.instructions.data.except != 0u) return 1;
    {
        lib_u16 flags = 0u;
        const lib_u16 expected = reset->profile <= X86_CORE_BASE_CPU_PROFILE_80186 ?
            0xf202u : 0x0202u;

        lib_memory_copy(&flags, fixture.memory + 0x6feu, sizeof(flags));
        if (flags != expected || (fixture.cpu.data.eflags & X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF) != 0u)
            return 1;
        x86_core_soft_test_cpu_support_bus_prepare(&fixture, reset->profile);
        fixture.memory[0x100u] = 0xcdu;
        fixture.memory[0x101u] = 0x30u;
        fixture.memory[0xc1u] = 0x02u;
        fixture.cpu.data.eflags |= X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF;
        x86_core_soft_cpu_execution_refresh(&fixture.execution);
        lib_memory_copy(&flags, fixture.memory + 0x6feu, sizeof(flags));
        if (flags != expected || fixture.cpu.data.eip != 0x200u ||
            fixture.cpu.data.sp != 0x6fau || fixture.acknowledgements != 0u ||
            fixture.faults != 0u) return 1;
    }
    x86_core_soft_test_cpu_support_bus_prepare(&fixture, reset->profile);
    fixture.memory[0x100u] = 0x90u;
    fixture.cpu.data.eflags |= X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF;
    fixture.interrupt = LIB_TRUE;
    fixture.fail_acknowledge = LIB_TRUE;
    x86_core_soft_cpu_execution_refresh(&fixture.execution);
    if (fixture.acknowledgements != 0u || !fixture.interrupt ||
        fixture.cpu.data.eip != 0x101u || fixture.cpu.data.sp != 0x700u ||
        !fixture.execution.stop_requested || fixture.faults != 1u ||
        fixture.fault.exception_mask != X86_CORE_BASE_VCPUINS_EXCEPT_CE ||
        fixture.fault.exception_code != LIB_STATUS_IO_ERROR ||
        fixture.instructions.data.except != X86_CORE_BASE_VCPUINS_EXCEPT_CE) return 1;
    fixture.fail_transfer = LIB_TRUE;
    return !x86_core_soft_cpu_read_linear(&fixture.execution, 0x100u, &value, 1u);
}

static lib_i32 x86_core_soft_test_cpu_bus_legacy_repeat_interrupt_resume(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086,
        X86_CORE_BASE_CPU_PROFILE_8088,
        X86_CORE_BASE_CPU_PROFILE_80186
    };

    for (lib_size index = 0u; index < sizeof(profiles) / sizeof(profiles[0]); ++index)
        for (lib_u8 nmi = 0u; nmi != 2u; ++nmi) {
            x86_core_soft_test_cpu_support_bus_fixture fixture;
            lib_u16 return_ip = 0u;
            const lib_u16 expected = profiles[index] <= X86_CORE_BASE_CPU_PROFILE_8088 ?
                0x101u : 0x100u;

            x86_core_soft_test_cpu_support_bus_prepare(&fixture, profiles[index]);
            fixture.memory[0x100u] = 0x2eu;
            fixture.memory[0x101u] = 0xf3u;
            fixture.memory[0x102u] = 0xa4u;
            fixture.memory[0x300u] = 0x5au;
            fixture.memory[nmi ? 0x09u : 0xc1u] = 0x02u;
            fixture.cpu.data.si = 0x300u;
            fixture.cpu.data.di = 0x400u;
            fixture.cpu.data.cx = 2u;
            if (nmi) {
                if (!x86_core_soft_cpu_request_nmi(&fixture.execution)) return 1;
            } else {
                fixture.cpu.data.eflags |= X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF;
                fixture.interrupt = LIB_TRUE;
            }
            x86_core_soft_cpu_execution_refresh(&fixture.execution);
            lib_memory_copy(&return_ip, fixture.memory + 0x6fau, sizeof(return_ip));
            if (fixture.acknowledgements != !nmi || fixture.memory[0x400u] != 0x5au ||
                fixture.cpu.data.cx != 1u || fixture.cpu.data.eip != 0x200u ||
                return_ip != expected) return 1;
        }
    return 0;
}

lib_i32 main(void)
{
    static const x86_core_soft_test_cpu_bus_reset_case cases[] = {
        {X86_CORE_BASE_CPU_PROFILE_8086, 0x000ffff0u, 0x000ffff0u},
        {X86_CORE_BASE_CPU_PROFILE_8088, 0x000ffff0u, 0x000ffff0u},
        {X86_CORE_BASE_CPU_PROFILE_80186, 0x000ffff0u, 0x000ffff0u},
        {X86_CORE_BASE_CPU_PROFILE_80286, 0x00ff0000u, 0x00fffff0u},
        {X86_CORE_BASE_CPU_PROFILE_80386, 0xffff0000u, 0xfffffff0u},
        {X86_CORE_BASE_CPU_PROFILE_80486SX, 0xffff0000u, 0xfffffff0u}
    };

    for (lib_size index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index)
        if (x86_core_soft_test_cpu_bus_cases(&cases[index])) return 1;
    if (x86_core_soft_test_cpu_bus_legacy_repeat_interrupt_resume()) return 1;
    lib_c_printf("%s\n", "CPU-EXECUTION-BUS:OK");
    return 0;
}
