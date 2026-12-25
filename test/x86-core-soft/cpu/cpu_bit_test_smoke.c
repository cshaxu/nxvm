#include "lib/types/memory_interface.h"
#include "support/cpu_operand_probe_fixture.h"
#include "lib/types/file_interface.h"

static lib_i32 x86_core_soft_test_cpu_bit_test_register_forms(x86_core_base_cpu_profile profile)
{
    static const lib_u8 opcodes[] = {0xa3u, 0xabu, 0xb3u, 0xbbu};
    static const lib_u32 expected[] = {2u, 2u, 0u, 0u};
    lib_u8 index;

    for (index = 0u; index < 4u; ++index) {
        lib_u8 operand32;
        for (operand32 = 0u; operand32 < 2u; ++operand32) {
            lib_u8 code[] = {0x66u, 0x0fu, opcodes[index], 0xc8u};
            x86_core_soft_test_cpu_support_instruction_fixture state;
            x86_core_soft_cpu_registers after;
            lib_u8 bytes = operand32 ? 4u : 3u;

            if (!operand32) {
                code[0] = 0x0fu;
                code[1] = opcodes[index];
                code[2] = 0xc8u;
            }
            x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);
            state.cpu.data.eax = operand32 ? 2u : 0xaabb0002u;
            state.cpu.data.ecx = 1u;
            state.cpu.data.eflags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF;
            if (x86_core_soft_test_cpu_support_instruction_run(&state, code, bytes, &after) != LIB_STATUS_OK ||
                state.fault.valid ||
                after.data.eax != (operand32 ? expected[index] :
                    (0xaabb0000u | (expected[index] & 0xffffu))) ||
                !X86_CORE_SOFT_CPU_BIT_IS_SET(after.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF)) return 0;
        }
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_bit_test_immediate_and_memory(x86_core_base_cpu_profile profile)
{
    static const lib_u8 groups[] = {4u, 5u, 6u, 7u};
    lib_u8 group;

    for (group = 0u; group < 4u; ++group) {
        lib_u8 code[] = {0x0fu, 0xbau,
            (lib_u8)(0xe1u + (groups[group] - 4u) * 8u), 1u};
        x86_core_soft_test_cpu_support_instruction_fixture state;
        x86_core_soft_cpu_registers after;

        x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);
        state.cpu.data.ecx = 2u;
        state.cpu.data.eflags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF;
        if (x86_core_soft_test_cpu_support_instruction_run(&state, code, sizeof(code), &after) !=
                LIB_STATUS_OK || state.fault.valid ||
            after.data.ecx != (group >= 2u ? 0u : 2u) ||
            !X86_CORE_SOFT_CPU_BIT_IS_SET(after.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF)) return 0;
    }
    {
        static const lib_u8 signed_code[] = {0x0fu, 0xabu, 0x0eu, 0x02u, 0x40u};
        static const lib_u8 immediate_code[] = {0x0fu, 0xbau, 0x2eu,
            0x00u, 0x40u, 0x10u};
        static const lib_u8 immediate32_code[] = {0x66u, 0x0fu, 0xbau,
            0x2eu, 0x08u, 0x40u, 0x21u};
        static const lib_u8 signed32_code[] = {0x66u, 0x0fu, 0xabu,
            0x0eu, 0x0cu, 0x40u};
        lib_u16 first = 0u, second = 0u, read = 0u;
        lib_u32 third = 0u, fourth = 0u;
        x86_core_soft_test_cpu_support_instruction_fixture state;
        x86_core_soft_cpu_registers after;

        x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);
        state.cpu.data.ecx = 0xffffu;
        state.cpu.data.eflags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF;
        if (x86_core_soft_test_cpu_support_instruction_write(&state, 0x4000u, &first, 2u,
                X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) != LIB_STATUS_OK ||
            x86_core_soft_test_cpu_support_instruction_write(&state, 0x4002u, &second, 2u,
                X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) != LIB_STATUS_OK ||
            x86_core_soft_test_cpu_support_instruction_run(&state, signed_code, sizeof(signed_code),
                &after) != LIB_STATUS_OK || state.fault.valid ||
            x86_core_soft_test_cpu_support_instruction_read(&state, 0x4000u, &read, 2u,
                X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, LIB_FALSE, LIB_FALSE, 0u) !=
                LIB_STATUS_OK || read != 0x8000u ||
            X86_CORE_SOFT_CPU_BIT_IS_SET(after.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF)) return 0;

        state.cpu.data.eip = 0u;
        state.cpu.data.eflags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF;
        if (x86_core_soft_test_cpu_support_instruction_run(&state, immediate_code, sizeof(immediate_code),
                &after) != LIB_STATUS_OK || state.fault.valid ||
            x86_core_soft_test_cpu_support_instruction_read(&state, 0x4002u, &read, 2u,
                X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, LIB_FALSE, LIB_FALSE, 0u) !=
                LIB_STATUS_OK || read != 0u ||
            x86_core_soft_test_cpu_support_instruction_read(&state, 0x4000u, &read, 2u,
                X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, LIB_FALSE, LIB_FALSE, 0u) !=
                LIB_STATUS_OK || read != 0x8001u ||
            X86_CORE_SOFT_CPU_BIT_IS_SET(after.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF)) return 0;

        state.cpu.data.eip = 0u;
        state.cpu.data.eflags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF;
        if (x86_core_soft_test_cpu_support_instruction_write(&state, 0x4008u, &third, 4u,
                X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) != LIB_STATUS_OK ||
            x86_core_soft_test_cpu_support_instruction_write(&state, 0x400cu, &fourth, 4u,
                X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) != LIB_STATUS_OK ||
            x86_core_soft_test_cpu_support_instruction_run(&state, immediate32_code,
                sizeof(immediate32_code), &after) != LIB_STATUS_OK ||
            state.fault.valid ||
            x86_core_soft_test_cpu_support_instruction_read(&state, 0x400cu, &fourth, 4u,
                X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, LIB_FALSE, LIB_FALSE, 0u) !=
                LIB_STATUS_OK || fourth != 0u ||
            x86_core_soft_test_cpu_support_instruction_read(&state, 0x4008u, &third, 4u,
                X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, LIB_FALSE, LIB_FALSE, 0u) !=
                LIB_STATUS_OK || third != 2u ||
            X86_CORE_SOFT_CPU_BIT_IS_SET(after.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF)) return 0;
        {
            static const struct {
                lib_u32 index, address, expected;
            } cases[] = {
                {0xffffffffu, 0x4008u, 0x80000002u},
                {0xffffffdfu, 0x4004u, 0x80000000u}
            };
            const lib_u32 zero = 0u;

            if (x86_core_soft_test_cpu_support_instruction_write(&state, 0x4004u, &zero, 4u,
                X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) != LIB_STATUS_OK) return 0;
            for (lib_size index = 0u; index < sizeof(cases) / sizeof(cases[0]);
                ++index) {
                state.cpu.data.eip = 0u;
                state.cpu.data.ecx = cases[index].index;
                if (x86_core_soft_test_cpu_support_instruction_run(&state, signed32_code, sizeof(signed32_code),
                        &after) != LIB_STATUS_OK || state.fault.valid ||
                    after.data.eip != sizeof(signed32_code) ||
                    x86_core_soft_test_cpu_support_instruction_read(&state, cases[index].address, &third, 4u,
                        X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, LIB_FALSE, LIB_FALSE, 0u) !=
                        LIB_STATUS_OK || third != cases[index].expected ||
                    (after.data.eflags & X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF) != 0u) return 0;
            }
        }
    }
    {
        static const lib_u8 memory_bt[] = {0x0fu, 0xa3u, 0x0eu, 0x00u, 0x40u};
        static const lib_u8 address32_bts[] = {0x67u, 0x66u, 0x0fu, 0xabu, 0x0eu};
        lib_u16 word = 2u, read16 = 0u;
        lib_u32 dword = 0u, read32 = 0u;
        x86_core_soft_test_cpu_support_instruction_fixture state;
        x86_core_soft_cpu_registers after;

        x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);
        state.cpu.data.ecx = 1u;
        if (x86_core_soft_test_cpu_support_instruction_write(&state, 0x4000u, &word, 2u,
                X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) != LIB_STATUS_OK ||
            x86_core_soft_test_cpu_support_instruction_run(&state, memory_bt, sizeof(memory_bt), &after) !=
                LIB_STATUS_OK || state.fault.valid ||
            x86_core_soft_test_cpu_support_instruction_read(&state, 0x4000u, &read16, 2u,
                X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, LIB_FALSE, LIB_FALSE, 0u) !=
                LIB_STATUS_OK || read16 != word ||
            !X86_CORE_SOFT_CPU_BIT_IS_SET(after.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF)) return 0;

        state.cpu.data.eip = 0u;
        state.cpu.data.esi = 0x4004u;
        state.cpu.data.ecx = 1u;
        if (x86_core_soft_test_cpu_support_instruction_write(&state, 0x4004u, &dword, 4u,
                X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) != LIB_STATUS_OK ||
            x86_core_soft_test_cpu_support_instruction_run(&state, address32_bts,
                sizeof(address32_bts), &after) != LIB_STATUS_OK ||
            state.fault.valid ||
            x86_core_soft_test_cpu_support_instruction_read(&state, 0x4004u, &read32, 4u,
                X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, LIB_FALSE, LIB_FALSE, 0u) !=
                LIB_STATUS_OK || read32 != 2u ||
            X86_CORE_SOFT_CPU_BIT_IS_SET(after.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF)) return 0;
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_bit_test_memory_destination_forms(x86_core_base_cpu_profile profile)
{
    static const lib_u8 opcodes[] = {0xa3u, 0xabu, 0xb3u, 0xbbu};
    lib_u8 form;

    for (form = 0u; form < 4u; ++form) {
        lib_u8 indexed[] = {0x0fu, opcodes[form], 0x0eu, 0x00u, 0x40u};
        lib_u8 immediate[] = {0x0fu, 0xbau,
            (lib_u8)(0x26u + form * 8u), 0x00u, 0x40u, 1u};
        lib_u16 value = 2u, read = 0u;
        x86_core_soft_test_cpu_support_instruction_fixture state;
        x86_core_soft_cpu_registers after;

        x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);
        state.cpu.data.ecx = 1u;
        if (x86_core_soft_test_cpu_support_instruction_write(&state, 0x4000u, &value, 2u,
                X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) != LIB_STATUS_OK ||
            x86_core_soft_test_cpu_support_instruction_run(&state, indexed, sizeof(indexed), &after) !=
                LIB_STATUS_OK || state.fault.valid ||
            x86_core_soft_test_cpu_support_instruction_read(&state, 0x4000u, &read, 2u,
                X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, LIB_FALSE, LIB_FALSE, 0u) !=
                LIB_STATUS_OK || read != (form >= 2u ? 0u : 2u) ||
            !X86_CORE_SOFT_CPU_BIT_IS_SET(after.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF)) return 0;

        state.cpu.data.eip = 0u;
        value = 2u;
        if (x86_core_soft_test_cpu_support_instruction_write(&state, 0x4000u, &value, 2u,
                X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) != LIB_STATUS_OK ||
            x86_core_soft_test_cpu_support_instruction_run(&state, immediate, sizeof(immediate), &after) !=
                LIB_STATUS_OK || state.fault.valid ||
            x86_core_soft_test_cpu_support_instruction_read(&state, 0x4000u, &read, 2u,
                X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, LIB_FALSE, LIB_FALSE, 0u) !=
                LIB_STATUS_OK || read != (form >= 2u ? 0u : 2u) ||
            !X86_CORE_SOFT_CPU_BIT_IS_SET(after.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF)) return 0;
    }
    return 1;
}

/* REAL_UD_TERMINAL_CPU_OWNER: illegal group and older profiles. */
static lib_i32 x86_core_soft_test_cpu_bit_test_rejection(void)
{
    static const lib_u8 bt_memory[] = {0x0fu, 0xa3u, 0x0eu, 0x00u, 0x50u};
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_80186, X86_CORE_BASE_CPU_PROFILE_80286,
        X86_CORE_BASE_CPU_PROFILE_80386, X86_CORE_BASE_CPU_PROFILE_80486SX
    };
    lib_u8 index;

    for (index = 0u; index < sizeof(profiles) / sizeof(profiles[0]); ++index) {
        const lib_bool modern = profiles[index] >= X86_CORE_BASE_CPU_PROFILE_80386;

        for (lib_u8 extension = 0u; extension < (modern ? 4u : 1u); ++extension)
        for (lib_u8 form = 0u; form < (modern ? 4u : 1u); ++form) {
            x86_core_soft_test_cpu_support_operand_probe_fixture fixture;
            x86_core_soft_test_cpu_support_instruction_fixture *state = &fixture.instruction;
            lib_u8 code[7] = {0u};
            lib_u8 bytes = 0u;

            if (modern) {
                if (form & 1u) code[bytes++] = 0x66u;
                code[bytes++] = 0x0fu;
                code[bytes++] = 0xbau;
                code[bytes++] = (lib_u8)((extension << 3u) | (form & 2u ? 6u : 0xc0u));
                if (form & 2u) { code[bytes++] = 0u; code[bytes++] = 0x50u; }
                code[bytes++] = 0u;
            } else {
                lib_memory_copy(code, bt_memory, sizeof(bt_memory));
                bytes = sizeof(bt_memory);
            }

            x86_core_soft_test_cpu_support_operand_probe_prepare(&fixture, profiles[index]);
            state->cpu.data.eflags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF;
            state->cpu.data.ecx = 0xaabbccddu;
            if (!x86_core_soft_test_cpu_support_instruction_expect_real_fault(state, code, bytes, 6u) ||
                fixture.operand_reads != 0u || fixture.operand_writes != 0u) return 0;
        }
    }
    return 1;
}

static lib_bool x86_core_soft_test_cpu_bit_test_register_indices(x86_core_base_cpu_profile profile)
{
    static const lib_u8 opcodes[] = {0xa3u, 0xabu, 0xb3u, 0xbbu};
    static const lib_u32 indices[] = {
        0u, 1u, 15u, 16u, 31u, 32u, 63u, 0xffffu, 0xffffffffu, 0x80000000u
    };
    static const lib_u32 values[] = {0u, 2u, 0xffffffffu};
    const lib_u32 arithmetic = X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_SF |
        X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF;

    for (lib_u8 operation = 0u; operation < sizeof(opcodes); ++operation)
    for (lib_u8 dword = 0u; dword < 2u; ++dword)
    for (lib_size index = 0u; index < sizeof(indices) / sizeof(indices[0]); ++index)
    for (lib_size value = 0u; value < sizeof(values) / sizeof(values[0]); ++value)
    for (lib_u8 alias = 0u; alias < 2u; ++alias) {
        x86_core_soft_test_cpu_support_instruction_fixture state;
        x86_core_soft_cpu_registers before, after;
        lib_u8 code[4] = {0u};
        lib_u8 bytes = 0u;
        const lib_u32 bit = 1u << (indices[index] & (dword ? 31u : 15u));
        lib_u32 original, expected;

        if (alias && value != 0u) continue;
        x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);
        state.cpu.data.eax = dword ? values[value] :
            0xaabb0000u | (values[value] & 0xffffu);
        state.cpu.data.ecx = indices[index];
        state.cpu.data.eflags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_DF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF;
        before = state.cpu;
        original = alias ? before.data.ecx : before.data.eax;
        expected = operation == 0u ? original : operation == 1u ? original | bit :
            operation == 2u ? original & ~bit : original ^ bit;
        if (dword) code[bytes++] = 0x66u;
        code[bytes++] = 0x0fu;
        code[bytes++] = opcodes[operation];
        code[bytes++] = alias ? 0xc9u : 0xc8u;
        if (x86_core_soft_test_cpu_support_instruction_run(&state, code, bytes, &after) != LIB_STATUS_OK ||
            state.fault.valid || state.delivered_exception.valid ||
            after.data.eip != bytes ||
            after.data.eax != (alias ? before.data.eax : expected) ||
            after.data.ecx != (alias ? expected : before.data.ecx) ||
            ((after.data.eflags & X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF) != 0u) != ((original & bit) != 0u) ||
            (after.data.eflags & ~arithmetic) != (before.data.eflags & ~arithmetic)) {
            lib_c_fprintf(lib_c_stderr,
                "bit index profile=%u op=%u dword=%u index=%08x value=%u alias=%u\n",
                (unsigned)profile, operation, dword, (unsigned)indices[index],
                (unsigned)value, alias);
            return LIB_FALSE;
        }
    }
    return LIB_TRUE;
}

/* Retain one profile-admission peek and one decode, not a third handler peek. */
static lib_bool x86_core_soft_test_cpu_bit_test_cold_modrm(x86_core_base_cpu_profile profile)
{
    for (lib_u8 operation = 4u; operation < 8u; ++operation) {
        x86_core_soft_test_cpu_support_operand_probe_fixture state;

        x86_core_soft_test_cpu_support_operand_probe_prepare(&state, profile);
        state.instruction.cpu.data.eip = 0x4ffeu;
        state.instruction.cpu.data.eax = 2u;
        state.instruction.memory[0x4ffeu] = 0x0fu;
        state.instruction.memory[0x4fffu] = 0xbau;
        state.instruction.memory[0x5000u] = (lib_u8)(0xc0u | (operation << 3u));
        state.instruction.memory[0x5001u] = 1u;
        x86_core_soft_cpu_execution_refresh(&state.instruction.execution);
        if (state.instruction.fault.valid || state.instruction.execution.stop_requested ||
            state.instruction.cpu.data.eip != 0x5002u || state.operand_reads != 2u ||
            state.instruction.cpu.data.eax != (operation < 6u ? 2u : 0u) ||
            (state.instruction.cpu.data.eflags & X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF) == 0u) {
            lib_c_fprintf(lib_c_stderr,
                "cold BA profile=%u operation=%u reads=%u ip=%x ax=%x flags=%x stop=%u\n",
                (unsigned)profile, operation, (unsigned)state.operand_reads,
                (unsigned)state.instruction.cpu.data.eip, (unsigned)state.instruction.cpu.data.eax,
                (unsigned)state.instruction.cpu.data.eflags,
                (unsigned)state.instruction.execution.stop_requested);
            return LIB_FALSE;
        }
    }
    return LIB_TRUE;
}

lib_i32 main(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_80386, X86_CORE_BASE_CPU_PROFILE_80486SX
    };

    if (!x86_core_soft_test_cpu_bit_test_rejection()) return 1;
    for (lib_size index = 0u; index < sizeof(profiles) / sizeof(profiles[0]); ++index)
        if (!x86_core_soft_test_cpu_bit_test_cold_modrm(profiles[index]) ||
            !x86_core_soft_test_cpu_bit_test_register_forms(profiles[index]) ||
            !x86_core_soft_test_cpu_bit_test_register_indices(profiles[index]) ||
            !x86_core_soft_test_cpu_bit_test_immediate_and_memory(profiles[index]) ||
            !x86_core_soft_test_cpu_bit_test_memory_destination_forms(profiles[index])) return 1;
    lib_c_printf("CPU-BIT-TEST:OK\n");
    return 0;
}
