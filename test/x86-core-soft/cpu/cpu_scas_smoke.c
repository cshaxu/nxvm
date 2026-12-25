#include "lib/types/memory_interface.h"
#include "support/cpu_instruction_fixture.h"
#include "lib/types/file_interface.h"
/* REAL_UD_TERMINAL_CPU_OWNER: SCAS prefix rejection is CPU-owned. */

#define X86_CORE_SOFT_TEST_CPU_SCAS_CMP_FLAGS (X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF | \
    X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_SF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF)

static void x86_core_soft_test_cpu_scas_seed(x86_core_soft_test_cpu_support_instruction_fixture *state)
{
    x86_core_soft_cpu_registers *cpu = &state->cpu;

    state->instructions.data.opr1 = 0xa5a5a5a5a5a5a5a5ull;
    state->instructions.data.opr2 = 0x5a5a5a5a5a5a5a5aull;
    cpu->data.eax = 0xaabb0010u; cpu->data.ecx = 0x11220003u;
    cpu->data.edx = 0x778899aau; cpu->data.ebx = 0xbbccdEeu;
    cpu->data.esp = 0x8000u; cpu->data.ebp = 0x120u;
    cpu->data.esi = 0x10u; cpu->data.edi = 0x20u;
    cpu->data.eflags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF;
    cpu->data.cs.base = 0u; cpu->data.es.base = 0x20000u;
    cpu->data.fs.base = 0x40000u;
}

static lib_i32 x86_core_soft_test_cpu_scas_others_same(const x86_core_soft_cpu_registers *before, const x86_core_soft_cpu_registers *after)
{
    return after->data.eax == before->data.eax &&
        after->data.edx == before->data.edx &&
        after->data.ebx == before->data.ebx &&
        after->data.esp == before->data.esp &&
        after->data.ebp == before->data.ebp &&
        after->data.esi == before->data.esi;
}

static lib_u32 x86_core_soft_test_cpu_scas_known_flags(x86_core_base_cpu_profile profile)
{
    return profile < X86_CORE_BASE_CPU_PROFILE_80286 ? 0x0fd5u : 0x7fd5u;
}

static lib_i32 x86_core_soft_test_cpu_scas_flags_match(x86_core_base_cpu_profile profile,
    const x86_core_soft_cpu_registers *before, const x86_core_soft_cpu_registers *after, lib_u32 expected)
{
    lib_u32 unchanged = x86_core_soft_test_cpu_scas_known_flags(profile) & ~X86_CORE_SOFT_TEST_CPU_SCAS_CMP_FLAGS;

    return (after->data.eflags & X86_CORE_SOFT_TEST_CPU_SCAS_CMP_FLAGS) == expected &&
        (after->data.eflags & unchanged) ==
        (before->data.eflags & unchanged);
}

static lib_i32 x86_core_soft_test_cpu_scas_single(x86_core_base_cpu_profile profile,
    const lib_u8 *code, lib_u8 bytes, lib_u8 width, lib_bool address32,
    lib_bool decrement)
{
    x86_core_soft_test_cpu_support_instruction_fixture state;
    x86_core_soft_cpu_registers before, after;
    lib_u32 image = width == 4u ? 0xaabb0001u : 1u;
    lib_u32 observed = 0u;
    lib_u32 index = address32 ? 0x1020u : 0x20u;
    lib_u32 physical = 0x20000u + index;

    x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);
    x86_core_soft_test_cpu_scas_seed(&state);
    state.cpu.data.edi = address32 ? index :
        (state.cpu.data.edi & 0xffff0000u) | index;
    if (decrement) state.cpu.data.eflags |= X86_CORE_SOFT_CPU_VCPU_EFLAGS_DF;
    lib_memory_copy(state.memory + physical, &image, width);
    before = state.cpu;
    if (x86_core_soft_test_cpu_support_instruction_run(&state, code, bytes, &after) != LIB_STATUS_OK ||
        state.fault.valid || after.data.eip != bytes ||
        !x86_core_soft_test_cpu_scas_others_same(&before, &after) ||
        after.data.ecx != before.data.ecx ||
        after.data.edi != (address32 ? index + (decrement ?
        -(lib_i32)width : width) : (before.data.edi & 0xffff0000u) |
        (lib_u16)(index + (decrement ? -(lib_i32)width : width))) ||
        !x86_core_soft_test_cpu_scas_flags_match(profile, &before, &after,
        X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF)) {
        lib_c_printf("SCAS single code=%02x profile=%u width=%u\n",
            code[0], profile, width);
        return 0;
    }
    lib_memory_copy(&observed, state.memory + physical, width);
    return observed == (width == 4u ? 0xaabb0001u : 1u);
}

static lib_i32 x86_core_soft_test_cpu_scas_flag_case(x86_core_base_cpu_profile profile,
    lib_u8 accumulator, lib_u8 image, lib_u32 expected)
{
    const lib_u8 code = 0xaeu;
    x86_core_soft_test_cpu_support_instruction_fixture state;
    x86_core_soft_cpu_registers before, after;

    x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);
    x86_core_soft_test_cpu_scas_seed(&state);
    state.cpu.data.eax = (state.cpu.data.eax & 0xffffff00u) | accumulator;
    state.memory[0x20020u] = image;
    before = state.cpu;
    if (x86_core_soft_test_cpu_support_instruction_run(&state, &code, 1u, &after) != LIB_STATUS_OK ||
        state.fault.valid || after.data.eip != 1u ||
        !x86_core_soft_test_cpu_scas_others_same(&before, &after) ||
        after.data.ecx != before.data.ecx || after.data.edi != 0x21u ||
        !x86_core_soft_test_cpu_scas_flags_match(profile,
            &before, &after, expected) ||
        state.memory[0x20020u] != image) return 0;
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_scas_rep(x86_core_base_cpu_profile profile,
    const lib_u8 *code, lib_u8 bytes, lib_u16 count,
    const lib_u8 image[3], lib_u16 expected_count, lib_u16 expected_di,
    lib_u32 expected_flags)
{
    x86_core_soft_test_cpu_support_instruction_fixture state;
    x86_core_soft_cpu_registers before, after;
    lib_u8 step;
    lib_u8 steps = count == 0u ? 1u : (lib_u8)(count - expected_count);

    x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);
    x86_core_soft_test_cpu_scas_seed(&state);
    state.cpu.data.ecx = 0x11220000u | count;
    lib_memory_copy(state.memory + 0x20020u, image, 3u);
    lib_memory_copy(state.memory, code, bytes);
    before = state.cpu;
    for (step = 0u; step != steps; ++step) {
        x86_core_soft_cpu_execution_refresh(&state.execution);
        if (state.execution.stop_requested) return 0;
    }
    after = state.cpu;
    if (state.fault.valid || after.data.eip != bytes ||
        !x86_core_soft_test_cpu_scas_others_same(&before, &after) ||
        after.data.ecx != ((before.data.ecx & 0xffff0000u) | expected_count) ||
        after.data.edi != ((before.data.edi & 0xffff0000u) | expected_di) ||
        !x86_core_soft_test_cpu_scas_flags_match(profile, &before, &after, expected_flags) ||
        lib_memory_compare(state.memory + 0x20020u, image, 3u) != 0) {
        lib_c_printf("SCAS REP profile=%u code=%02x count=%u\n",
            profile, code[0], count);
        return 0;
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_scas_expect_ud(x86_core_base_cpu_profile profile,
    const lib_u8 *code, lib_u8 bytes)
{
    x86_core_soft_test_cpu_support_instruction_fixture state;
    const lib_u32 image = 0x11223344u;

    x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);
    x86_core_soft_test_cpu_scas_seed(&state);
    lib_memory_copy(state.memory + 0x20020u, &image, sizeof(image));
    return x86_core_soft_test_cpu_support_instruction_expect_real_fault(&state, code, bytes, 6u) &&
        lib_memory_compare(state.memory + 0x20020u,
            &image, sizeof(image)) == 0;
}

static lib_i32 x86_core_soft_test_cpu_scas_test_rejections(void)
{
    static const x86_core_base_cpu_profile legacy[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286
    };
    static const lib_u8 attr[][4] = {
        {0x66u,0xaeu}, {0x67u,0xafu}, {0x66u,0x67u,0xafu},
        {0xf3u,0x66u,0xaeu}, {0xf2u,0x67u,0xafu},
        {0xf3u,0x66u,0x67u,0xafu}
    };
    static const lib_u8 attr_bytes[] = {2u, 2u, 3u, 3u, 3u, 4u};
    static const lib_u8 locks[][5] = {
        {0xf0u,0xaeu}, {0xf0u,0xafu}, {0xf0u,0xf3u,0xaeu},
        {0xf0u,0xf2u,0xafu}, {0xf0u,0x66u,0xafu},
        {0xf0u,0x67u,0xaeu}, {0xf0u,0x66u,0x67u,0xafu},
        {0xf0u,0xf3u,0x66u,0x67u,0xafu}
    };
    static const lib_u8 lock_bytes[] = {2u, 2u, 3u, 3u, 3u, 3u, 4u, 5u};
    static const x86_core_base_cpu_profile modern[] = {
        X86_CORE_BASE_CPU_PROFILE_80386, X86_CORE_BASE_CPU_PROFILE_80486SX
    };
    lib_u8 profile, form;

    for (profile = 0u; profile != sizeof(legacy) / sizeof(legacy[0]); ++profile)
        for (form = 0u; form != sizeof(attr_bytes); ++form)
            if (!x86_core_soft_test_cpu_scas_expect_ud(legacy[profile], attr[form],
                attr_bytes[form])) return 0;
    for (profile = 0u; profile != sizeof(modern) / sizeof(modern[0]); ++profile)
        for (form = 0u; form != sizeof(lock_bytes); ++form)
            if (!x86_core_soft_test_cpu_scas_expect_ud(modern[profile],
                locks[form], lock_bytes[form])) return 0;
    return 1;
}

static void x86_core_soft_test_cpu_scas_prepare_protected(x86_core_base_cpu_profile profile,
    x86_core_soft_test_cpu_support_instruction_fixture *state, lib_u32 es_limit)
{
    x86_core_soft_test_cpu_support_instruction_prepare(state, profile);
    x86_core_soft_test_cpu_scas_seed(state);
    state->cpu.data.cr0 |= X86_CORE_BASE_VCPU_CR0_PE;
    state->cpu.data.cs.flagValid = LIB_TRUE;
    state->cpu.data.cs.selector = 0x08u;
    state->cpu.data.cs.sregtype = X86_CORE_SOFT_CPU_SREG_CODE;
    state->cpu.data.cs.base = 0x2000u;
    state->cpu.data.cs.limit = 0xffffu;
    state->cpu.data.cs.seg.executable = LIB_TRUE;
    state->cpu.data.cs.seg.exec.readable = LIB_TRUE;
    state->cpu.data.es.flagValid = LIB_TRUE;
    state->cpu.data.es.selector = 0x10u;
    state->cpu.data.es.sregtype = X86_CORE_SOFT_CPU_SREG_DATA;
    state->cpu.data.es.base = 0x3000u;
    state->cpu.data.es.limit = es_limit;
    state->cpu.data.es.seg.data.writable = LIB_TRUE;
    state->cpu.data.ss.flagValid = LIB_TRUE;
    state->cpu.data.ss.selector = 0x18u;
    state->cpu.data.ss.sregtype = X86_CORE_SOFT_CPU_SREG_STACK;
    state->cpu.data.ss.base = 0x4000u;
    state->cpu.data.ss.limit = 0xffffu;
    state->cpu.data.ss.seg.data.writable = LIB_TRUE;
}

static lib_i32 x86_core_soft_test_cpu_scas_test_protected(x86_core_base_cpu_profile profile)
{
    static const lib_u8 single[] = {0xaeu};
    static const lib_u8 rep[] = {0xf3u, 0xaeu};
    x86_core_soft_test_cpu_support_instruction_fixture state;
    x86_core_soft_cpu_registers before, after;

    x86_core_soft_test_cpu_scas_prepare_protected(profile, &state, 0x0fu);
    state.cpu.data.edi = 0x10u;
    state.memory[0x3010u] = 1u;
    state.memory[0x2000u] = single[0];
    before = state.cpu;
    x86_core_soft_cpu_execution_refresh(&state.execution);
    after = state.cpu;
    if (!x86_core_soft_cpu_is_shutdown(&state.execution) || state.execution.stop_requested || state.fault.valid || !state.delivered_exception.valid ||
        state.delivered_exception.exception_mask != X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN ||
        after.data.eip != 0u || after.data.eax != before.data.eax ||
        after.data.ecx != before.data.ecx ||
        !x86_core_soft_test_cpu_scas_others_same(&before, &after) ||
        after.data.edi != before.data.edi ||
        after.data.eflags != before.data.eflags ||
        lib_memory_compare(&before.data.es, &after.data.es,
            sizeof(before.data.es)) != 0 || state.memory[0x3010u] != 1u)
        return 0;

    x86_core_soft_test_cpu_scas_prepare_protected(profile, &state, 0x10u);
    state.cpu.data.edi = 0x10u;
    state.cpu.data.ecx = 0x11220003u;
    state.memory[0x3010u] = 0x10u;
    state.memory[0x3011u] = 1u;
    lib_memory_copy(state.memory + 0x2000u, rep, sizeof(rep));
    before = state.cpu;
    x86_core_soft_cpu_execution_refresh(&state.execution);
    if (state.execution.stop_requested) return 0;
    x86_core_soft_cpu_execution_refresh(&state.execution);
    after = state.cpu;
    return x86_core_soft_cpu_is_shutdown(&state.execution) && !state.execution.stop_requested && !state.fault.valid && state.delivered_exception.valid &&
        state.delivered_exception.exception_mask == X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN &&
        after.data.eip == 0u && after.data.eax == before.data.eax &&
        after.data.ecx == 0x11220002u && after.data.edi == 0x11u &&
        x86_core_soft_test_cpu_scas_others_same(&before, &after) &&
        after.data.eflags == (profile == X86_CORE_BASE_CPU_PROFILE_80486SX ?
            before.data.eflags : X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF) &&
        lib_memory_compare(&before.data.es, &after.data.es,
            sizeof(before.data.es)) == 0 &&
        state.memory[0x3010u] == 0x10u && state.memory[0x3011u] == 1u;
}

lib_i32 main(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386,
        X86_CORE_BASE_CPU_PROFILE_80486SX
    };
    static const lib_u8 ae = 0xaeu, af = 0xafu;
    static const lib_u8 dword[] = {0x66u, 0xafu};
    static const lib_u8 address[] = {0x67u, 0xaeu};
    static const lib_u8 both[] = {0x66u, 0x67u, 0xafu};
    static const lib_u8 cs[] = {0x2eu, 0xaeu}, fs[] = {0x64u, 0xaeu};
    static const lib_u8 repe[] = {0xf3u, 0xaeu};
    static const lib_u8 repne[] = {0xf2u, 0xaeu};
    static const lib_u8 equals[] = {0x10u, 1u, 0x10u};
    static const lib_u8 unequal[] = {1u, 0x10u, 1u};
    static const lib_u8 zero[] = {1u, 1u, 1u};
    static const lib_u8 one[] = {0x10u, 1u, 1u};
    static const x86_core_base_cpu_profile modern[] = {
        X86_CORE_BASE_CPU_PROFILE_80386, X86_CORE_BASE_CPU_PROFILE_80486SX
    };
    lib_u8 profile;

    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]); ++profile)
        if (!x86_core_soft_test_cpu_scas_single(profiles[profile], &ae, 1u, 1u,
                LIB_FALSE, LIB_FALSE) ||
            !x86_core_soft_test_cpu_scas_single(profiles[profile], &af, 1u, 2u,
                LIB_FALSE, LIB_FALSE) ||
            !x86_core_soft_test_cpu_scas_rep(profiles[profile], repe, 2u, 0u, zero,
                0u, 0x20u, 0u) ||
            !x86_core_soft_test_cpu_scas_rep(profiles[profile], repe, 2u, 1u, one,
                0u, 0x21u, X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF) ||
            !x86_core_soft_test_cpu_scas_rep(profiles[profile], repne, 2u, 0u, zero,
                0u, 0x20u, 0u) ||
            !x86_core_soft_test_cpu_scas_rep(profiles[profile], repne, 2u, 1u, unequal,
                0u, 0x21u, X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF) ||
            !x86_core_soft_test_cpu_scas_rep(profiles[profile], repe, 2u, 3u, equals,
                1u, 0x22u, X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF) ||
            !x86_core_soft_test_cpu_scas_rep(profiles[profile], repne, 2u, 3u, unequal,
                1u, 0x22u, X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF)) {
            lib_c_printf("SCAS stage=profile %u\n", profile);
            return 1;
        }
    if (!x86_core_soft_test_cpu_scas_test_rejections()) {
        lib_c_printf("SCAS stage=rejections\n");
        return 1;
    }
    for (profile = 0u; profile != sizeof(modern) / sizeof(modern[0]); ++profile) {
        if (!x86_core_soft_test_cpu_scas_single(modern[profile], dword, 2u, 4u,
                LIB_FALSE, LIB_FALSE) ||
            !x86_core_soft_test_cpu_scas_single(modern[profile], address, 2u, 1u,
                LIB_TRUE, LIB_FALSE) ||
            !x86_core_soft_test_cpu_scas_single(modern[profile], both, 3u, 4u,
                LIB_TRUE, LIB_FALSE) ||
            !x86_core_soft_test_cpu_scas_single(modern[profile], &af, 1u, 2u,
                LIB_FALSE, LIB_TRUE) ||
            !x86_core_soft_test_cpu_scas_single(modern[profile], cs, 2u, 1u,
                LIB_FALSE, LIB_FALSE) ||
            !x86_core_soft_test_cpu_scas_single(modern[profile], fs, 2u, 1u,
                LIB_FALSE, LIB_FALSE)) {
            lib_c_printf("SCAS stage=attributes\n");
            return 1;
        }
        if (!x86_core_soft_test_cpu_scas_flag_case(modern[profile], 0x10u, 0x01u,
                X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF) ||
            !x86_core_soft_test_cpu_scas_flag_case(modern[profile], 0x10u, 0x10u,
                X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF) ||
            !x86_core_soft_test_cpu_scas_flag_case(modern[profile], 0x00u, 0x01u,
                X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_SF) ||
            !x86_core_soft_test_cpu_scas_flag_case(modern[profile], 0x80u, 0x01u,
                X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF) ||
            !x86_core_soft_test_cpu_scas_test_protected(modern[profile])) {
            lib_c_printf("SCAS stage=flags/rejections/protected\n");
            return 1;
        }
    }
    lib_c_printf("SCAS:OK\n");
    lib_c_printf("SCAS-PROFILES:OK\n");
    return 0;
}
