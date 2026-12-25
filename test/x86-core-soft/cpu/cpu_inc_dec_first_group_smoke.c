#include "lib/types/scalar_interface.h"
#include "lib/types/file_interface.h"
#include "support/cpu_instruction_fixture.h"
/* REAL_UD_TERMINAL_CPU_OWNER: original invalid forms stay CPU-owned. */

#define X86_CORE_SOFT_TEST_CPU_INC_DEC_MEMORY 0x5000u
#define X86_CORE_SOFT_TEST_CPU_INC_DEC_DEFINED_FLAGS (X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_SF | \
    X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF)
#define X86_CORE_SOFT_TEST_CPU_DEFINED_FLAGS (X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_SF | \
    X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF)
#define X86_CORE_SOFT_TEST_CPU_MUL_DEFINED_FLAGS (X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF)

typedef x86_core_soft_test_cpu_support_instruction_fixture x86_core_soft_test_cpu_inc_dec_machine;

static lib_i32 x86_core_soft_test_cpu_inc_dec_prepare(x86_core_base_cpu_profile profile,
    x86_core_soft_test_cpu_inc_dec_machine *state)
{
    x86_core_soft_test_cpu_support_instruction_prepare(state, profile);
    return 1;
}

static lib_u32 *x86_core_soft_test_cpu_inc_dec_register(x86_core_soft_cpu_registers *cpu, lib_u8 index)
{
    switch (index) {
    case 0: return &cpu->data.eax;
    case 1: return &cpu->data.ecx;
    case 2: return &cpu->data.edx;
    case 3: return &cpu->data.ebx;
    case 4: return &cpu->data.esp;
    case 5: return &cpu->data.ebp;
    case 6: return &cpu->data.esi;
    case 7: return &cpu->data.edi;
    default: return LIB_NULL;
    }
}

static lib_i32 x86_core_soft_test_cpu_inc_dec_flags_match(lib_u32 flags, lib_u32 expected,
    lib_u32 preserved)
{
    return (flags & X86_CORE_SOFT_TEST_CPU_INC_DEC_DEFINED_FLAGS) == expected &&
        (flags & X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF) == preserved;
}

static lib_i32 x86_core_soft_test_cpu_inc_dec_test_register_forms(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386,
        X86_CORE_BASE_CPU_PROFILE_80486SX
    };
    lib_u8 profile;
    lib_u8 index;
    lib_u8 decrement;
    lib_u8 operand32;

    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]); ++profile)
    for (index = 0u; index != 8u; ++index)
    for (decrement = 0u; decrement != 2u; ++decrement)
    for (operand32 = 0u; operand32 != (profiles[profile] >=
        X86_CORE_BASE_CPU_PROFILE_80386 ? 2u : 1u); ++operand32)
    for (lib_u8 carry = 0u; carry < 2u; ++carry)
    for (lib_u8 boundary = 0u; boundary < 7u; ++boundary) {
        lib_u8 code[2] = {(lib_u8)(0x40u + index + decrement * 8u),0u};
        const lib_u32 mask = operand32 ? 0xffffffffu : 0xffffu;
        const lib_u32 sign = operand32 ? 0x80000000u : 0x8000u;
        const struct {
            lib_u32 value;
            lib_u32 increment_flags;
            lib_u32 decrement_flags;
        } cases[] = {
            {0u, 0u, X86_CORE_SOFT_CPU_VCPU_EFLAGS_SF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF},
            {1u, 0u, X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF},
            {0x0fu, X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF, 0u},
            {0x10u, X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF, X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF},
            {sign - 1u, X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_SF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF |
                X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF, 0u},
            {sign, X86_CORE_SOFT_CPU_VCPU_EFLAGS_SF, X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF |
                X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF},
            {mask, X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF,
                X86_CORE_SOFT_CPU_VCPU_EFLAGS_SF}
        };
        const lib_u32 before = (operand32 ? 0u : 0xaabb0000u) |
            cases[boundary].value;
        const lib_u32 expected = (before & ~mask) |
            ((decrement ? cases[boundary].value - 1u :
                cases[boundary].value + 1u) & mask);
        const lib_u32 flags = decrement ? cases[boundary].decrement_flags :
            cases[boundary].increment_flags;
        const lib_u32 preserved = X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_DF |
            (carry ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF : 0u);
        x86_core_soft_test_cpu_inc_dec_machine state;
        x86_core_soft_cpu_registers original;
        x86_core_soft_cpu_registers after = {0};
        x86_core_base_cpu_diagnostic diagnostic;
        lib_u32 *reg;
        lib_i32 failed = !x86_core_soft_test_cpu_inc_dec_prepare(profiles[profile], &state);

        if (operand32) { code[0] = 0x66u; code[1] = (lib_u8)(0x40u + index + decrement * 8u); }
        if (!failed) {
            reg = x86_core_soft_test_cpu_inc_dec_register(&state.cpu, index);
            *reg = before;
            state.cpu.data.eflags = preserved;
            original = state.cpu;
            failed |= !x86_core_soft_test_cpu_support_instruction_inc_dec_run(&state, code, operand32 ? 2u : 1u, LIB_FALSE,
                &after, &diagnostic) || diagnostic.first_fault.valid ||
                after.data.eip != (operand32 ? 2u : 1u) ||
                *x86_core_soft_test_cpu_inc_dec_register(&after, index) != expected ||
                after.data.eflags != (flags | preserved);
            for (lib_u8 other = 0u; other < 8u; ++other) {
                if (other != index && *x86_core_soft_test_cpu_inc_dec_register(&after, other) !=
                    *x86_core_soft_test_cpu_inc_dec_register(&original, other)) failed = 1;
            }
        }
        if (failed) return 0;
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_inc_dec_test_rm_forms(void)
{
    static const lib_u8 forms[][6] = {
        { 0xfeu, 0xc0u }, { 0xfeu, 0xc8u }, { 0xffu, 0xc0u }, { 0xffu, 0xc8u },
        { 0xfeu, 0x06u, 0x00u, 0x50u }, { 0xfeu, 0x0eu, 0x00u, 0x50u },
        { 0xffu, 0x06u, 0x00u, 0x50u }, { 0xffu, 0x0eu, 0x00u, 0x50u },
        { 0x66u, 0xffu, 0x06u, 0x00u, 0x50u },
        { 0x66u, 0xffu, 0x0eu, 0x00u, 0x50u }
    };
    static const lib_u8 lengths[] = { 2u, 2u, 2u, 2u, 4u, 4u, 4u, 4u, 5u, 5u };
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386,
        X86_CORE_BASE_CPU_PROFILE_80486SX
    };
    lib_u8 profile;
    lib_u8 form;
    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]); ++profile)
    for (form = 0u; form != sizeof(lengths); ++form) {
        if (form >= 8u && profiles[profile] < X86_CORE_BASE_CPU_PROFILE_80386) continue;
        const lib_i32 decrement = (form & 1u) != 0u;
        const lib_u8 bytes = form < 2u || (form >= 4u && form < 6u) ? 1u :
            (form < 8u ? 2u : 4u);
        const lib_u32 before = decrement ? (bytes == 1u ? 0x80u :
            (bytes == 2u ? 0x8000u : 0x80000000u)) : (bytes == 1u ? 0x7fu :
            (bytes == 2u ? 0x7fffu : 0x7fffffffu));
        const lib_u32 expected = decrement ? (before - 1u) : (before + 1u);
        const lib_u32 flags = decrement ?
            (X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF |
                (bytes == 1u ? 0u : X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF)) :
            (X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_SF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF |
                (bytes == 1u ? 0u : X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF));
        x86_core_soft_test_cpu_inc_dec_machine state;
        x86_core_soft_cpu_registers after = {0};
        x86_core_base_cpu_diagnostic diagnostic;
        lib_u32 observed = 0u;
        lib_i32 failed = !x86_core_soft_test_cpu_inc_dec_prepare(profiles[profile], &state);

        if (!failed) {
            state.cpu.data.eax = before;
            state.cpu.data.eflags = decrement ? 0u : X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF;
            if (form >= 4u) failed |= x86_core_soft_test_cpu_support_instruction_write(&state,
                X86_CORE_SOFT_TEST_CPU_INC_DEC_MEMORY, &before, bytes, X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) != LIB_STATUS_OK;
            failed |= !x86_core_soft_test_cpu_support_instruction_inc_dec_run(&state, forms[form], lengths[form], LIB_FALSE, &after,
                &diagnostic) || diagnostic.first_fault.valid ||
                !x86_core_soft_test_cpu_inc_dec_flags_match(after.data.eflags, flags,
                    decrement ? 0u : X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF);
            if (form < 4u) {
                const lib_u32 mask = bytes == 1u ? 0xffu : 0xffffu;
                failed |= (after.data.eax & mask) != expected;
            } else {
                failed |= x86_core_soft_test_cpu_support_instruction_read(&state, X86_CORE_SOFT_TEST_CPU_INC_DEC_MEMORY,
                    &observed, bytes, X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, LIB_FALSE, LIB_FALSE, 0u) != LIB_STATUS_OK || observed != expected;
            }
        }
        if (failed) return 0;
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_inc_dec_test_address_and_profile(void)
{
    static const lib_u8 address_code[] = { 0x67u,0x66u,0xffu,0x06u,
        0x00u,0x50u,0x00u,0x00u };
    static const lib_u8 rejected_prefixes[][2] = {
        {0x66u,0x40u}, {0x66u,0x48u}
    };
    static const x86_core_base_cpu_profile legacy_profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286
    };
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_80386, X86_CORE_BASE_CPU_PROFILE_80486SX
    };
    static const lib_u8 accepted_legacy[] = { 0xffu,0xc0u };
    x86_core_soft_test_cpu_inc_dec_machine state;
    x86_core_soft_cpu_registers after;
    x86_core_base_cpu_diagnostic diagnostic;
    lib_u32 value;
    lib_i32 failed = 0;

    for (lib_size index = 0u; index < sizeof(profiles) / sizeof(profiles[0]);
        ++index) {
        failed = !x86_core_soft_test_cpu_inc_dec_prepare(profiles[index], &state);
        if (failed) return 0;
        value = 0x7fffffffu;
        state.cpu.data.esi = X86_CORE_SOFT_TEST_CPU_INC_DEC_MEMORY;
        state.cpu.data.eflags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF;
        failed |= x86_core_soft_test_cpu_support_instruction_write(&state, X86_CORE_SOFT_TEST_CPU_INC_DEC_MEMORY,
            &value, sizeof(value), X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) != LIB_STATUS_OK ||
            !x86_core_soft_test_cpu_support_instruction_inc_dec_run(&state, address_code, sizeof(address_code), LIB_FALSE, &after,
                &diagnostic) || diagnostic.first_fault.valid ||
            x86_core_soft_test_cpu_support_instruction_read(&state, X86_CORE_SOFT_TEST_CPU_INC_DEC_MEMORY,
                &value, sizeof(value), X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, LIB_FALSE, LIB_FALSE, 0u) != LIB_STATUS_OK ||
            value != 0x80000000u || !x86_core_soft_test_cpu_inc_dec_flags_match(after.data.eflags,
                X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_SF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF |
                X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF, X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF);
        if (failed) return 0;
    }

    {
        lib_u8 profile;
        lib_u8 opcode;
        for (profile = 0u; profile != sizeof(legacy_profiles) / sizeof(legacy_profiles[0]);
            ++profile)
        for (opcode = 0u; opcode != sizeof(rejected_prefixes) / sizeof(rejected_prefixes[0]);
            ++opcode) {
            failed = !x86_core_soft_test_cpu_inc_dec_prepare(legacy_profiles[profile], &state);
            if (!failed) {
                state.cpu.data.eax = 0x11227fffu;
                state.cpu.data.eflags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF;
                if (legacy_profiles[profile] == X86_CORE_BASE_CPU_PROFILE_8086) {
                    failed |= !x86_core_soft_test_cpu_support_instruction_inc_dec_run(&state, rejected_prefixes[opcode],
                        sizeof(rejected_prefixes[opcode]), LIB_TRUE, &after, &diagnostic) ||
                        !diagnostic.first_fault.valid || !X86_CORE_SOFT_CPU_BIT_IS_SET(
                        diagnostic.first_fault.exception_mask, X86_CORE_BASE_VCPUINS_EXCEPT_UD) ||
                        after.data.eax != 0x11227fffu ||
                        after.data.eflags != X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF || after.data.eip != 0u;
                } else {
                    failed |= !x86_core_soft_test_cpu_support_instruction_expect_real_fault(&state,
                        rejected_prefixes[opcode], sizeof(rejected_prefixes[opcode]),
                        6u);
                }
            }
            if (failed) return 0;
        }
    }

    failed = !x86_core_soft_test_cpu_inc_dec_prepare(X86_CORE_BASE_CPU_PROFILE_80186, &state);
    if (!failed) {
        state.cpu.data.eax = 0xaabb7fffu;
        state.cpu.data.eflags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF;
        failed |= !x86_core_soft_test_cpu_support_instruction_inc_dec_run(&state, accepted_legacy, sizeof(accepted_legacy), LIB_FALSE,
            &after, &diagnostic) || diagnostic.first_fault.valid ||
            after.data.eax != 0xaabb8000u || !x86_core_soft_test_cpu_inc_dec_flags_match(after.data.eflags,
                X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_SF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF |
                X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF, X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF);
    }
    return !failed;
}

static lib_i32 x86_core_soft_test_cpu_inc_dec_test_not_neg_forms(void)
{
    static const lib_u8 forms[][6] = {
        { 0xf6u,0xd0u }, { 0xf6u,0xd8u }, { 0xf7u,0xd0u }, { 0xf7u,0xd8u },
        { 0x66u,0xf7u,0xd0u }, { 0x66u,0xf7u,0xd8u },
        { 0xf6u,0x16u,0x00u,0x50u }, { 0xf6u,0x1eu,0x00u,0x50u },
        { 0xf7u,0x16u,0x00u,0x50u }, { 0xf7u,0x1eu,0x00u,0x50u },
        { 0x66u,0xf7u,0x16u,0x00u,0x50u },
        { 0x66u,0xf7u,0x1eu,0x00u,0x50u }
    };
    static const lib_u8 lengths[] = { 2u,2u,2u,2u,3u,3u,4u,4u,4u,4u,5u,5u };
    const lib_u32 saved_flags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF |
        X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_SF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF;
    lib_u8 form;

    for (form = 0u; form != sizeof(lengths); ++form) {
        const lib_i32 negate = (form & 1u) != 0u;
        const lib_u8 bytes = form == 0u || form == 1u || form == 6u || form == 7u ?
            1u : (form == 2u || form == 3u || form == 8u || form == 9u ? 2u : 4u);
        const lib_u32 mask = bytes == 1u ? 0xffu :
            (bytes == 2u ? 0xffffu : 0xffffffffu);
        const lib_u32 before = negate ? (bytes == 1u ? 0x80u :
            (bytes == 2u ? 0x8000u : 0x80000000u)) :
            (bytes == 1u ? 0x5au : (bytes == 2u ? 0xa55au : 0x5aa55aa5u));
        const lib_u32 expected = negate ? (0u - before) & mask : (~before) & mask;
        const lib_u32 neg_flags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF |
            X86_CORE_SOFT_CPU_VCPU_EFLAGS_SF | (bytes == 1u ? 0u : X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF);
        x86_core_soft_test_cpu_inc_dec_machine state;
        x86_core_soft_cpu_registers after;
        x86_core_base_cpu_diagnostic diagnostic;
        lib_u32 observed = 0u;
        lib_i32 failed = !x86_core_soft_test_cpu_inc_dec_prepare(X86_CORE_BASE_CPU_PROFILE_80386, &state);

        if (!failed) {
            state.cpu.data.eax = before;
            state.cpu.data.eflags = saved_flags;
            if (form >= 6u) failed |= x86_core_soft_test_cpu_support_instruction_write(&state,
                X86_CORE_SOFT_TEST_CPU_INC_DEC_MEMORY, &before, bytes, X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) != LIB_STATUS_OK;
            failed |= !x86_core_soft_test_cpu_support_instruction_inc_dec_run(&state, forms[form], lengths[form], LIB_FALSE, &after,
                &diagnostic) || diagnostic.first_fault.valid;
            if (negate) {
                failed |= (after.data.eflags & (X86_CORE_SOFT_TEST_CPU_INC_DEC_DEFINED_FLAGS | X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF)) !=
                    neg_flags;
            } else {
                failed |= after.data.eflags != saved_flags;
            }
            if (form < 6u) {
                failed |= (after.data.eax & mask) != expected;
            } else {
                failed |= x86_core_soft_test_cpu_support_instruction_read(&state, X86_CORE_SOFT_TEST_CPU_INC_DEC_MEMORY,
                    &observed, bytes, X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, LIB_FALSE, LIB_FALSE, 0u) != LIB_STATUS_OK || observed != expected;
            }
        }
        if (failed) return 0;
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_inc_dec_test_not_neg_address_and_profile(void)
{
    static const lib_u8 address_code[] = { 0x67u,0x66u,0xf7u,0x1eu,
        0x00u,0x50u,0x00u,0x00u };
    static const lib_u8 rejected_prefix[] = { 0x66u,0xf7u,0xd0u };
    static const lib_u8 accepted_legacy[] = { 0xf7u,0xd0u };
    const lib_u32 saved_flags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF |
        X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_SF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF;
    x86_core_soft_test_cpu_inc_dec_machine state;
    x86_core_soft_cpu_registers after;
    x86_core_base_cpu_diagnostic diagnostic;
    lib_u32 value = 0x80000000u;
    lib_i32 failed = !x86_core_soft_test_cpu_inc_dec_prepare(X86_CORE_BASE_CPU_PROFILE_80386, &state);

    if (!failed) {
        state.cpu.data.esi = X86_CORE_SOFT_TEST_CPU_INC_DEC_MEMORY;
        state.cpu.data.eflags = saved_flags;
        failed |= x86_core_soft_test_cpu_support_instruction_write(&state, X86_CORE_SOFT_TEST_CPU_INC_DEC_MEMORY,
            &value, sizeof(value), X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) != LIB_STATUS_OK ||
            !x86_core_soft_test_cpu_support_instruction_inc_dec_run(&state, address_code, sizeof(address_code), LIB_FALSE, &after,
                &diagnostic) || diagnostic.first_fault.valid ||
            x86_core_soft_test_cpu_support_instruction_read(&state, X86_CORE_SOFT_TEST_CPU_INC_DEC_MEMORY, &value,
                sizeof(value), X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, LIB_FALSE, LIB_FALSE, 0u) != LIB_STATUS_OK || value != 0x80000000u ||
            (after.data.eflags & (X86_CORE_SOFT_TEST_CPU_INC_DEC_DEFINED_FLAGS | X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF)) !=
                (X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_SF |
                    X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF);
    }
    if (failed) return 0;

    failed = !x86_core_soft_test_cpu_inc_dec_prepare(X86_CORE_BASE_CPU_PROFILE_80286, &state);
    if (!failed) {
        state.cpu.data.eax = 0x11225aa5u;
        state.cpu.data.eflags = saved_flags;
        failed |= !x86_core_soft_test_cpu_support_instruction_expect_real_fault(&state, rejected_prefix,
            sizeof(rejected_prefix), 6u);
    }
    if (failed) return 0;

    failed = !x86_core_soft_test_cpu_inc_dec_prepare(X86_CORE_BASE_CPU_PROFILE_80186, &state);
    if (!failed) {
        state.cpu.data.eax = 0xaabb5aa5u;
        state.cpu.data.eflags = saved_flags;
        failed |= !x86_core_soft_test_cpu_support_instruction_inc_dec_run(&state, accepted_legacy, sizeof(accepted_legacy), LIB_FALSE,
            &after, &diagnostic) || diagnostic.first_fault.valid ||
            after.data.eax != 0xaabba55au || after.data.eflags != saved_flags;
    }
    return !failed;
}

static lib_i32 x86_core_soft_test_cpu_inc_dec_test_test_forms(void)
{
    static const lib_u8 forms[][9] = {
        { 0xa8u,0x80u }, { 0xa9u,0u,0x80u },
        { 0x66u,0xa9u,0u,0u,0u,0x80u },
        { 0xf6u,0xc0u,0x80u }, { 0xf7u,0xc0u,0u,0x80u },
        { 0x66u,0xf7u,0xc0u,0u,0u,0u,0x80u },
        { 0xf6u,0x06u,0u,0x50u,0x80u },
        { 0xf7u,0x06u,0u,0x50u,0u,0x80u },
        { 0x66u,0xf7u,0x06u,0u,0x50u,0u,0u,0u,0x80u }
    };
    static const lib_u8 lengths[] = { 2u,3u,6u,3u,4u,7u,5u,6u,9u };
    const lib_u32 initial_flags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF |
        X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF;
    lib_u8 form;

    for (form = 0u; form != sizeof(lengths); ++form) {
        const lib_u8 bytes = form == 0u || form == 3u || form == 6u ? 1u :
            (form == 1u || form == 4u || form == 7u ? 2u : 4u);
        const lib_u32 mask = bytes == 1u ? 0xffu :
            (bytes == 2u ? 0xffffu : 0xffffffffu);
        const lib_u32 expected_flags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_SF |
            (bytes == 1u ? 0u : X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF);
        const lib_i32 memory = form >= 6u;
        x86_core_soft_test_cpu_inc_dec_machine state;
        x86_core_soft_cpu_registers after;
        x86_core_base_cpu_diagnostic diagnostic;
        lib_u32 before = 0xffffffffu;
        lib_u32 observed = 0u;
        lib_i32 failed = !x86_core_soft_test_cpu_inc_dec_prepare(X86_CORE_BASE_CPU_PROFILE_80386, &state);

        if (!failed) {
            state.cpu.data.eax = before;
            state.cpu.data.eflags = initial_flags;
            if (memory) failed |= x86_core_soft_test_cpu_support_instruction_write(&state,
                X86_CORE_SOFT_TEST_CPU_INC_DEC_MEMORY, &before, bytes, X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) != LIB_STATUS_OK;
            failed |= !x86_core_soft_test_cpu_support_instruction_inc_dec_run(&state, forms[form], lengths[form], LIB_FALSE, &after,
                &diagnostic) || diagnostic.first_fault.valid ||
                after.data.eax != before ||
                (after.data.eflags & X86_CORE_SOFT_TEST_CPU_DEFINED_FLAGS) != expected_flags;
            if (memory) failed |= x86_core_soft_test_cpu_support_instruction_read(&state,
                X86_CORE_SOFT_TEST_CPU_INC_DEC_MEMORY, &observed, bytes, X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, LIB_FALSE, LIB_FALSE, 0u) != LIB_STATUS_OK ||
                observed != (before & mask);
        }
        if (failed) return 0;
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_inc_dec_test_accumulator_profiles(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386
    };
    static const lib_u8 forms[][3] = {
        {0xa8u, 0x80u, 0u}, {0xa9u, 0u, 0x80u}
    };
    static const lib_u8 lengths[] = {2u, 3u};
    static const lib_u8 dword[] = {0x66u, 0xa9u, 0u, 0u, 0u, 0x80u};
    const lib_u32 initial_flags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF |
        X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF;
    lib_u8 profile;
    lib_u8 form;

    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]); ++profile)
    for (form = 0u; form != sizeof(lengths); ++form) {
        x86_core_soft_test_cpu_inc_dec_machine state;
        x86_core_soft_cpu_registers after;
        x86_core_base_cpu_diagnostic diagnostic;
        lib_u32 expected = form == 0u ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_SF :
            X86_CORE_SOFT_CPU_VCPU_EFLAGS_SF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF;
        lib_i32 failed = !x86_core_soft_test_cpu_inc_dec_prepare(profiles[profile], &state);

        if (!failed) {
            state.cpu.data.eax = 0xaabbffffu;
            state.cpu.data.eflags = initial_flags;
            failed |= !x86_core_soft_test_cpu_support_instruction_inc_dec_run(&state, forms[form], lengths[form], LIB_FALSE, &after,
                &diagnostic) || diagnostic.first_fault.valid || after.data.eip !=
                lengths[form] || after.data.eax != 0xaabbffffu ||
                (after.data.eflags & X86_CORE_SOFT_TEST_CPU_DEFINED_FLAGS) != expected ||
                (after.data.eflags & ~X86_CORE_SOFT_TEST_CPU_DEFINED_FLAGS) !=
                (initial_flags & ~X86_CORE_SOFT_TEST_CPU_DEFINED_FLAGS);
        }
        if (failed)
            return 0;
    }
    for (profile = 0u; profile != 3u; ++profile) {
        x86_core_soft_test_cpu_inc_dec_machine state;
        lib_i32 failed = !x86_core_soft_test_cpu_inc_dec_prepare(profiles[profile], &state);

        if (!failed) {
            state.cpu.data.eax = 0xaabbffffu;
            state.cpu.data.eflags = initial_flags;
            failed |= !x86_core_soft_test_cpu_support_instruction_expect_real_fault(&state, dword,
                sizeof(dword), 6u);
        }
        if (failed)
            return 0;
    }
    {
        x86_core_soft_test_cpu_inc_dec_machine state;
        x86_core_soft_cpu_registers after;
        x86_core_base_cpu_diagnostic diagnostic;
        lib_i32 failed = !x86_core_soft_test_cpu_inc_dec_prepare(X86_CORE_BASE_CPU_PROFILE_80386, &state);

        if (!failed) {
            state.cpu.data.eax = 0xffffffffu;
            state.cpu.data.eflags = initial_flags;
            failed |= !x86_core_soft_test_cpu_support_instruction_inc_dec_run(&state, dword, sizeof(dword), LIB_FALSE, &after,
                &diagnostic) || diagnostic.first_fault.valid || after.data.eip !=
                sizeof(dword) || after.data.eax != 0xffffffffu ||
                (after.data.eflags & X86_CORE_SOFT_TEST_CPU_DEFINED_FLAGS) !=
                (X86_CORE_SOFT_CPU_VCPU_EFLAGS_SF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF) ||
                (after.data.eflags & ~X86_CORE_SOFT_TEST_CPU_DEFINED_FLAGS) !=
                (initial_flags & ~X86_CORE_SOFT_TEST_CPU_DEFINED_FLAGS);
        }
        if (failed)
            return 0;
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_inc_dec_test_test_address_and_profile(void)
{
    static const lib_u8 address_code[] = { 0x67u,0x66u,0xf7u,0x06u,
        0u,0u,0u,0x80u };
    static const lib_u8 rejected_prefix[] = { 0x66u,0xa9u,0u,0u,0u,0x80u };
    static const lib_u8 accepted_legacy[] = { 0xa9u,0u,0x80u };
    const lib_u32 initial_flags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF |
        X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF;
    x86_core_soft_test_cpu_inc_dec_machine state;
    x86_core_soft_cpu_registers after;
    x86_core_base_cpu_diagnostic diagnostic;
    lib_u32 value = 0xffffffffu;
    lib_i32 failed = !x86_core_soft_test_cpu_inc_dec_prepare(X86_CORE_BASE_CPU_PROFILE_80386, &state);

    if (!failed) {
        state.cpu.data.esi = X86_CORE_SOFT_TEST_CPU_INC_DEC_MEMORY;
        state.cpu.data.eax = value;
        state.cpu.data.eflags = initial_flags;
        failed |= x86_core_soft_test_cpu_support_instruction_write(&state, X86_CORE_SOFT_TEST_CPU_INC_DEC_MEMORY,
            &value, sizeof(value), X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) != LIB_STATUS_OK ||
            !x86_core_soft_test_cpu_support_instruction_inc_dec_run(&state, address_code, sizeof(address_code), LIB_FALSE, &after,
                &diagnostic) || diagnostic.first_fault.valid || after.data.eax != value ||
            x86_core_soft_test_cpu_support_instruction_read(&state, X86_CORE_SOFT_TEST_CPU_INC_DEC_MEMORY, &value,
                sizeof(value), X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, LIB_FALSE, LIB_FALSE, 0u) != LIB_STATUS_OK || value != 0xffffffffu ||
            (after.data.eflags & X86_CORE_SOFT_TEST_CPU_DEFINED_FLAGS) !=
                (X86_CORE_SOFT_CPU_VCPU_EFLAGS_SF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF);
    }
    if (failed) return 0;

    failed = !x86_core_soft_test_cpu_inc_dec_prepare(X86_CORE_BASE_CPU_PROFILE_80286, &state);
    if (!failed) {
        state.cpu.data.eax = 0x1122ffffu;
        state.cpu.data.eflags = initial_flags;
        failed |= !x86_core_soft_test_cpu_support_instruction_expect_real_fault(&state, rejected_prefix,
            sizeof(rejected_prefix), 6u);
    }
    if (failed) return 0;

    failed = !x86_core_soft_test_cpu_inc_dec_prepare(X86_CORE_BASE_CPU_PROFILE_80186, &state);
    if (!failed) {
        state.cpu.data.eax = 0xaabbffffu;
        state.cpu.data.eflags = initial_flags;
        failed |= !x86_core_soft_test_cpu_support_instruction_inc_dec_run(&state, accepted_legacy, sizeof(accepted_legacy), LIB_FALSE,
            &after, &diagnostic) || diagnostic.first_fault.valid ||
            after.data.eax != 0xaabbffffu ||
            (after.data.eflags & X86_CORE_SOFT_TEST_CPU_DEFINED_FLAGS) !=
                (X86_CORE_SOFT_CPU_VCPU_EFLAGS_SF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF);
    }
    return !failed;
}

static lib_i32 x86_core_soft_test_cpu_inc_dec_test_mul_imul_forms(void)
{
    static const lib_u8 forms[][5] = {
        { 0xf6u,0xe1u }, { 0xf6u,0xe9u }, { 0xf7u,0xe1u }, { 0xf7u,0xe9u },
        { 0x66u,0xf7u,0xe1u }, { 0x66u,0xf7u,0xe9u },
        { 0xf6u,0x26u,0u,0x50u }, { 0xf6u,0x2eu,0u,0x50u },
        { 0xf7u,0x26u,0u,0x50u }, { 0xf7u,0x2eu,0u,0x50u },
        { 0x66u,0xf7u,0x26u,0u,0x50u },
        { 0x66u,0xf7u,0x2eu,0u,0x50u }
    };
    static const lib_u8 lengths[] = { 2u,2u,2u,2u,3u,3u,4u,4u,4u,4u,5u,5u };
    lib_u8 form;

    for (form = 0u; form != sizeof(lengths); ++form) {
        const lib_i32 signed_multiply = (form & 1u) != 0u;
        const lib_i32 memory = form >= 6u;
        const lib_u8 bytes = form == 0u || form == 1u || form == 6u || form == 7u ?
            1u : (form == 2u || form == 3u || form == 8u || form == 9u ? 2u : 4u);
        const lib_u32 source = memory ? 2u : 2u;
        const lib_u32 accumulator = memory ? (bytes == 1u ? 0x80u :
            (bytes == 2u ? 0x8000u : 0x80000000u)) : 2u;
        const lib_u32 expected_lo = memory ? (bytes == 1u ? (signed_multiply ?
            0xff00u : 0x0100u) : 0u) : 4u;
        const lib_u32 expected_hi = memory ? (bytes == 1u ? 0u :
            (signed_multiply ? (bytes == 2u ? 0xffffu : 0xffffffffu) : 1u)) : 0u;
        const lib_u32 expected_flags = memory ? X86_CORE_SOFT_TEST_CPU_MUL_DEFINED_FLAGS : 0u;
        x86_core_soft_test_cpu_inc_dec_machine state;
        x86_core_soft_cpu_registers after;
        x86_core_base_cpu_diagnostic diagnostic;
        lib_u32 observed = 0u;
        lib_i32 failed = !x86_core_soft_test_cpu_inc_dec_prepare(X86_CORE_BASE_CPU_PROFILE_80386, &state);

        if (!failed) {
            state.cpu.data.eax = accumulator;
            state.cpu.data.ecx = source;
            state.cpu.data.edx = 0xaabbccddu;
            state.cpu.data.eflags = X86_CORE_SOFT_TEST_CPU_MUL_DEFINED_FLAGS;
            if (memory) failed |= x86_core_soft_test_cpu_support_instruction_write(&state,
                X86_CORE_SOFT_TEST_CPU_INC_DEC_MEMORY, &source, bytes, X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) != LIB_STATUS_OK;
            failed |= !x86_core_soft_test_cpu_support_instruction_inc_dec_run(&state, forms[form], lengths[form], LIB_FALSE, &after,
                &diagnostic) || diagnostic.first_fault.valid ||
                (after.data.eflags & X86_CORE_SOFT_TEST_CPU_MUL_DEFINED_FLAGS) != expected_flags;
            if (bytes == 1u) {
                failed |= after.data.ax != expected_lo;
            } else if (bytes == 2u) {
                failed |= after.data.ax != expected_lo || after.data.dx != expected_hi;
            } else {
                failed |= after.data.eax != expected_lo || after.data.edx != expected_hi;
            }
            if (memory) failed |= x86_core_soft_test_cpu_support_instruction_read(&state,
                X86_CORE_SOFT_TEST_CPU_INC_DEC_MEMORY, &observed, bytes, X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, LIB_FALSE, LIB_FALSE, 0u) != LIB_STATUS_OK || observed != source;
        }
        if (failed) return 0;
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_inc_dec_test_imul_sign_extension_profiles(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386
    };
    lib_u8 profile_index;
    lib_u8 width_index;

    for (profile_index = 0u; profile_index != sizeof(profiles) / sizeof(profiles[0]);
        ++profile_index)
    for (width_index = 0u; width_index != (profiles[profile_index] ==
        X86_CORE_BASE_CPU_PROFILE_80386 ? 3u : 2u); ++width_index) {
        static const lib_u8 code[][3] = {
            { 0xf6u, 0xe9u }, { 0xf7u, 0xe9u }, { 0x66u, 0xf7u, 0xe9u }
        };
        const lib_u8 bytes = width_index == 0u ? 1u :
            (width_index == 1u ? 2u : 4u);
        const lib_u32 initial_eax = bytes == 1u ? 0x112233ffu :
            (bytes == 2u ? 0x1122ffffu : 0xffffffffu);
        const lib_u32 initial_edx = 0xaabbccddu;
        const lib_u32 expected_eax = bytes != 4u ? 0x1122ffffu :
            0xffffffffu;
        const lib_u32 expected_edx = bytes == 1u ? initial_edx :
            (bytes == 2u ? 0xaabbffffu : 0xffffffffu);
        x86_core_soft_test_cpu_inc_dec_machine state;
        x86_core_soft_cpu_registers after;
        x86_core_base_cpu_diagnostic diagnostic;
        lib_i32 failed = !x86_core_soft_test_cpu_inc_dec_prepare(profiles[profile_index], &state);

        if (!failed) {
            state.cpu.data.eax = initial_eax;
            state.cpu.data.ecx = 1u;
            state.cpu.data.edx = initial_edx;
            state.cpu.data.eflags = X86_CORE_SOFT_TEST_CPU_MUL_DEFINED_FLAGS |
                X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF;
            failed |= !x86_core_soft_test_cpu_support_instruction_inc_dec_run(&state, code[width_index], bytes == 4u ?
                3u : 2u, LIB_FALSE, &after, &diagnostic) || diagnostic.first_fault.valid ||
                after.data.eax != expected_eax || after.data.edx != expected_edx ||
                (after.data.eflags & X86_CORE_SOFT_TEST_CPU_MUL_DEFINED_FLAGS) != 0u ||
                after.data.cx != 1u;
        }
        if (failed) return 0;
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_inc_dec_test_mul_imul_address_and_profile(void)
{
    static const lib_u8 address_code[] = { 0x67u,0x66u,0xf7u,0x2eu };
    static const lib_u8 rejected_prefix[] = { 0x66u,0xf7u,0xe0u };
    static const lib_u8 accepted_legacy[] = { 0xf7u,0xe0u };
    x86_core_soft_test_cpu_inc_dec_machine state;
    x86_core_soft_cpu_registers after;
    x86_core_base_cpu_diagnostic diagnostic;
    lib_u32 source = 2u;
    lib_i32 failed = !x86_core_soft_test_cpu_inc_dec_prepare(X86_CORE_BASE_CPU_PROFILE_80386, &state);

    if (!failed) {
        state.cpu.data.esi = X86_CORE_SOFT_TEST_CPU_INC_DEC_MEMORY;
        state.cpu.data.eax = 0x80000000u;
        state.cpu.data.edx = 0x11223344u;
        state.cpu.data.eflags = 0u;
        failed |= x86_core_soft_test_cpu_support_instruction_write(&state, X86_CORE_SOFT_TEST_CPU_INC_DEC_MEMORY, &source,
            sizeof(source), X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) != LIB_STATUS_OK || !x86_core_soft_test_cpu_support_instruction_inc_dec_run(&state, address_code,
                sizeof(address_code), LIB_FALSE, &after, &diagnostic) ||
            diagnostic.first_fault.valid || after.data.eax != 0u ||
            after.data.edx != 0xffffffffu ||
            (after.data.eflags & X86_CORE_SOFT_TEST_CPU_MUL_DEFINED_FLAGS) != X86_CORE_SOFT_TEST_CPU_MUL_DEFINED_FLAGS ||
            x86_core_soft_test_cpu_support_instruction_read(&state, X86_CORE_SOFT_TEST_CPU_INC_DEC_MEMORY, &source,
                sizeof(source), X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, LIB_FALSE, LIB_FALSE, 0u) != LIB_STATUS_OK || source != 2u;
    }
    if (failed) return 0;

    failed = !x86_core_soft_test_cpu_inc_dec_prepare(X86_CORE_BASE_CPU_PROFILE_80286, &state);
    if (!failed) {
        state.cpu.data.eax = 0x11220002u;
        state.cpu.data.edx = 0xaabbccddu;
        state.cpu.data.eflags = X86_CORE_SOFT_TEST_CPU_MUL_DEFINED_FLAGS;
        failed |= !x86_core_soft_test_cpu_support_instruction_expect_real_fault(&state, rejected_prefix,
            sizeof(rejected_prefix), 6u);
    }
    if (failed) return 0;

    failed = !x86_core_soft_test_cpu_inc_dec_prepare(X86_CORE_BASE_CPU_PROFILE_80186, &state);
    if (!failed) {
        state.cpu.data.eax = 0xaabb0002u;
        state.cpu.data.edx = 0x11223344u;
        state.cpu.data.eflags = X86_CORE_SOFT_TEST_CPU_MUL_DEFINED_FLAGS;
        failed |= !x86_core_soft_test_cpu_support_instruction_inc_dec_run(&state, accepted_legacy, sizeof(accepted_legacy), LIB_FALSE,
            &after, &diagnostic) || diagnostic.first_fault.valid ||
            after.data.ax != 4u || after.data.dx != 0u ||
            (after.data.eflags & X86_CORE_SOFT_TEST_CPU_MUL_DEFINED_FLAGS) != 0u;
    }
    return !failed;
}

static lib_i32 x86_core_soft_test_cpu_inc_dec_test_div_idiv_forms(void)
{
    static const lib_u8 forms[][5] = {
        { 0xf6u,0xf1u }, { 0xf6u,0xf9u }, { 0xf7u,0xf1u }, { 0xf7u,0xf9u },
        { 0x66u,0xf7u,0xf1u }, { 0x66u,0xf7u,0xf9u },
        { 0xf6u,0x36u,0u,0x50u }, { 0xf6u,0x3eu,0u,0x50u },
        { 0xf7u,0x36u,0u,0x50u }, { 0xf7u,0x3eu,0u,0x50u },
        { 0x66u,0xf7u,0x36u,0u,0x50u },
        { 0x66u,0xf7u,0x3eu,0u,0x50u }
    };
    static const lib_u8 lengths[] = { 2u,2u,2u,2u,3u,3u,4u,4u,4u,4u,5u,5u };
    lib_u8 form;

    for (form = 0u; form != sizeof(lengths); ++form) {
        const lib_i32 signed_divide = (form & 1u) != 0u;
        const lib_i32 memory = form >= 6u;
        const lib_u8 bytes = form == 0u || form == 1u || form == 6u || form == 7u ?
            1u : (form == 2u || form == 3u || form == 8u || form == 9u ? 2u : 4u);
        const lib_u32 mask = bytes == 1u ? 0xffu :
            (bytes == 2u ? 0xffffu : 0xffffffffu);
        const lib_u32 source = signed_divide && memory ? mask - 1u : 2u;
        const lib_u32 quotient = signed_divide ? (memory ? 2u : mask - 1u) : 2u;
        const lib_u32 remainder = signed_divide ? mask : 1u;
        x86_core_soft_test_cpu_inc_dec_machine state;
        x86_core_soft_cpu_registers after;
        x86_core_base_cpu_diagnostic diagnostic;
        lib_u32 observed = 0u;
        lib_i32 failed = !x86_core_soft_test_cpu_inc_dec_prepare(X86_CORE_BASE_CPU_PROFILE_80386, &state);

        if (!failed) {
            state.cpu.data.eax = signed_divide ?
                (bytes == 1u ? 0xfffbu : mask - 4u) : 5u;
            state.cpu.data.edx = signed_divide && bytes != 1u ? mask : 0u;
            state.cpu.data.ecx = source;
            state.cpu.data.eflags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF;
            if (memory) failed |= x86_core_soft_test_cpu_support_instruction_write(&state,
                X86_CORE_SOFT_TEST_CPU_INC_DEC_MEMORY, &source, bytes, X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) != LIB_STATUS_OK;
            failed |= !x86_core_soft_test_cpu_support_instruction_inc_dec_run(&state, forms[form], lengths[form], LIB_FALSE, &after,
                &diagnostic) || diagnostic.first_fault.valid;
            if (bytes == 1u) {
                failed |= after.data.al != quotient || after.data.ah != remainder;
            } else if (bytes == 2u) {
                failed |= after.data.ax != quotient || after.data.dx != remainder;
            } else {
                failed |= after.data.eax != quotient || after.data.edx != remainder;
            }
            if (memory) failed |= x86_core_soft_test_cpu_support_instruction_read(&state,
                X86_CORE_SOFT_TEST_CPU_INC_DEC_MEMORY, &observed, bytes, X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, LIB_FALSE, LIB_FALSE, 0u) != LIB_STATUS_OK ||
                observed != (source & mask);
        }
        if (failed) return 0;
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_inc_dec_test_div_idiv_attribute_and_profile(void)
{
    static const lib_u8 address_code[] = { 0x67u,0x66u,0xf7u,0x3eu };
    static const lib_u8 rejected_prefix[] = { 0x66u,0xf7u,0xf1u };
    static const lib_u8 accepted_legacy[] = { 0xf7u,0xf1u };
    x86_core_soft_test_cpu_inc_dec_machine state;
    x86_core_soft_cpu_registers after;
    x86_core_base_cpu_diagnostic diagnostic;
    lib_u32 source = 0xfffffffeu;
    lib_i32 failed = !x86_core_soft_test_cpu_inc_dec_prepare(X86_CORE_BASE_CPU_PROFILE_80386, &state);

    if (!failed) {
        state.cpu.data.esi = X86_CORE_SOFT_TEST_CPU_INC_DEC_MEMORY;
        state.cpu.data.eax = 0xfffffffbu;
        state.cpu.data.edx = 0xffffffffu;
        failed |= x86_core_soft_test_cpu_support_instruction_write(&state, X86_CORE_SOFT_TEST_CPU_INC_DEC_MEMORY, &source,
            sizeof(source), X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) != LIB_STATUS_OK || !x86_core_soft_test_cpu_support_instruction_inc_dec_run(&state, address_code,
                sizeof(address_code), LIB_FALSE, &after, &diagnostic) ||
            diagnostic.first_fault.valid || after.data.eax != 2u ||
            after.data.edx != 0xffffffffu;
    }
    if (failed) return 0;

    failed = !x86_core_soft_test_cpu_inc_dec_prepare(X86_CORE_BASE_CPU_PROFILE_80286, &state);
    if (!failed) {
        state.cpu.data.eax = 0x11220005u;
        state.cpu.data.edx = 0xaabbccddu;
        state.cpu.data.ecx = 2u;
        state.cpu.data.eflags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF;
        failed |= !x86_core_soft_test_cpu_support_instruction_expect_real_fault(&state, rejected_prefix,
            sizeof(rejected_prefix), 6u);
    }
    if (failed) return 0;

    failed = !x86_core_soft_test_cpu_inc_dec_prepare(X86_CORE_BASE_CPU_PROFILE_80186, &state);
    if (!failed) {
        state.cpu.data.eax = 5u;
        state.cpu.data.edx = 0u;
        state.cpu.data.ecx = 2u;
        failed |= !x86_core_soft_test_cpu_support_instruction_inc_dec_run(&state, accepted_legacy, sizeof(accepted_legacy), LIB_FALSE,
            &after, &diagnostic) || diagnostic.first_fault.valid ||
            after.data.ax != 2u || after.data.dx != 1u;
    }
    return !failed;
}

static lib_bool x86_core_soft_test_cpu_inc_dec_test_word_dividend_capture(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_8088,
        X86_CORE_BASE_CPU_PROFILE_80186, X86_CORE_BASE_CPU_PROFILE_80286,
        X86_CORE_BASE_CPU_PROFILE_80386
    };
    static const struct {
        lib_u16 high, low, divisor, quotient, remainder;
        lib_bool signed_divide, fault;
    } cases[] = {
        {0x8000u, 0u, 0xffffu, 0x8000u, 0x8000u, LIB_FALSE, LIB_FALSE},
        {0xfffeu, 0xffffu, 0xffffu, 0xffffu, 0xfffeu, LIB_FALSE, LIB_FALSE},
        {0xffffu, 0xffffu, 2u, 0u, 0xffffu, LIB_TRUE, LIB_FALSE},
        {0xffffu, 0xfffbu, 2u, 0xfffeu, 0xffffu, LIB_TRUE, LIB_FALSE},
        {0xffffu, 0xfffbu, 0xfffeu, 2u, 0xffffu, LIB_TRUE, LIB_FALSE},
        {0x8000u, 0u, 0xffffu, 0u, 0u, LIB_TRUE, LIB_TRUE},
        {0xffffu, 0xffffu, 0xffffu, 0u, 0u, LIB_FALSE, LIB_TRUE},
        {0x8000u, 0u, 0u, 0u, 0u, LIB_FALSE, LIB_TRUE}
    };
    lib_u8 profile, case_index, memory;

    for (profile = 0u; profile < sizeof(profiles) / sizeof(profiles[0]); ++profile)
    for (case_index = 0u; case_index < sizeof(cases) / sizeof(cases[0]); ++case_index)
    for (memory = 0u; memory < 2u; ++memory) {
        lib_u8 code[4] = {0xf7u};
        lib_u8 bytes = 2u;
        const lib_u32 dividend = ((lib_u32)cases[case_index].high << 16u) |
            cases[case_index].low;
        x86_core_soft_test_cpu_inc_dec_machine state;
        x86_core_soft_cpu_registers after;
        x86_core_base_cpu_diagnostic diagnostic;

        code[1] = cases[case_index].signed_divide ? (memory ? 0x3eu : 0xf9u) :
            (memory ? 0x36u : 0xf1u);
        if (memory) { code[bytes++] = 0u; code[bytes++] = 0x50u; }
        x86_core_soft_test_cpu_support_instruction_prepare(&state, profiles[profile]);
        state.cpu.data.eax = 0xaabb0000u | cases[case_index].low;
        state.cpu.data.edx = 0xccdd0000u | cases[case_index].high;
        state.cpu.data.ecx = 0x11220000u | cases[case_index].divisor;
        if (memory && x86_core_soft_test_cpu_support_instruction_write(&state, X86_CORE_SOFT_TEST_CPU_INC_DEC_MEMORY,
                &cases[case_index].divisor, 2u, X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) !=
                LIB_STATUS_OK) return LIB_FALSE;
        if (!x86_core_soft_test_cpu_support_instruction_inc_dec_run(&state, code, bytes, LIB_FALSE, &after,
                &diagnostic)) {
            lib_c_fprintf(lib_c_stderr, "div run profile=%u case=%u memory=%u fault=%u/%x stop=%u\n",
                (unsigned)profile, (unsigned)case_index, (unsigned)memory,
                (unsigned)diagnostic.first_fault.valid,
                (unsigned)diagnostic.first_fault.exception_mask,
                (unsigned)state.execution.stop_requested);
            return LIB_FALSE;
        }
        if (cases[case_index].fault) {
            if (!state.delivered_exception.valid ||
                    !X86_CORE_SOFT_CPU_BIT_IS_SET(state.delivered_exception.exception_mask,
                        X86_CORE_BASE_VCPUINS_EXCEPT_DE)) return LIB_FALSE;
            /* Exact failed-frame/register publication belongs to S9. */
        } else if (state.instructions.data.opr1 != dividend ||
                after.data.eax != (0xaabb0000u | cases[case_index].quotient) ||
                after.data.edx != (0xccdd0000u | cases[case_index].remainder) ||
                after.data.ecx != (0x11220000u | cases[case_index].divisor) ||
                after.data.eip != bytes || diagnostic.first_fault.valid)
        {
            lib_c_fprintf(lib_c_stderr, "div result profile=%u case=%u memory=%u opr1=%llx eax=%x edx=%x\n",
                (unsigned)profile, (unsigned)case_index, (unsigned)memory,
                (unsigned long long)state.instructions.data.opr1,
                (unsigned)after.data.eax, (unsigned)after.data.edx);
            return LIB_FALSE;
        }
    }
    return LIB_TRUE;
}

int main(void)
{
    if (!x86_core_soft_test_cpu_inc_dec_test_register_forms() ||
        !x86_core_soft_test_cpu_inc_dec_test_rm_forms() ||
        !x86_core_soft_test_cpu_inc_dec_test_address_and_profile() ||
        !x86_core_soft_test_cpu_inc_dec_test_not_neg_forms() ||
        !x86_core_soft_test_cpu_inc_dec_test_not_neg_address_and_profile() ||
        !x86_core_soft_test_cpu_inc_dec_test_test_forms() ||
        !x86_core_soft_test_cpu_inc_dec_test_accumulator_profiles() ||
        !x86_core_soft_test_cpu_inc_dec_test_test_address_and_profile() ||
        !x86_core_soft_test_cpu_inc_dec_test_mul_imul_forms() ||
        !x86_core_soft_test_cpu_inc_dec_test_imul_sign_extension_profiles() ||
        !x86_core_soft_test_cpu_inc_dec_test_mul_imul_address_and_profile() ||
        !x86_core_soft_test_cpu_inc_dec_test_div_idiv_forms() ||
        !x86_core_soft_test_cpu_inc_dec_test_div_idiv_attribute_and_profile() ||
        !x86_core_soft_test_cpu_inc_dec_test_word_dividend_capture()) {
        lib_c_fprintf(lib_c_stderr, "%s", "CPU-INC-DEC-GROUP:FAIL\n");
        return 1;
    }
    lib_c_printf("%s\n", "INC-DEC:OK");
    lib_c_printf("%s\n", "NOT-NEG:OK");
    lib_c_printf("%s\n", "TEST:OK");
    lib_c_printf("%s\n", "MUL-IMUL:OK");
    lib_c_printf("%s\n", "IMUL-SIGN-EXTENSION-PROFILES:OK");
    lib_c_printf("%s\n", "DIV-IDIV:OK");
    lib_c_printf("%s\n", "GROUP45-INC-DEC-PROFILES:OK");
    lib_c_printf("%s\n", "PRIMARY-INC-DEC-PROFILES:OK");
    lib_c_printf("%s\n", "ACCUMULATOR-TEST-PROFILES:OK");
    lib_c_printf("%s\n", "CPU-INC-DEC-GROUP:OK");
    return 0;
}
