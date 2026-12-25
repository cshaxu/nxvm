#include "lib/types/memory_interface.h"
#include "support/cpu_instruction_fixture.h"
#include "lib/types/file_interface.h"
/* REAL_UD_TERMINAL_CPU_OWNER: invalid BOUND stops at the CPU. */

static lib_i32 x86_core_soft_test_cpu_bound_same_state(const x86_core_soft_cpu_registers *before, const x86_core_soft_cpu_registers *after)
{
    return before->data.eax == after->data.eax &&
        before->data.ecx == after->data.ecx &&
        before->data.edx == after->data.edx &&
        before->data.ebx == after->data.ebx &&
        before->data.esp == after->data.esp &&
        before->data.ebp == after->data.ebp &&
        before->data.esi == after->data.esi &&
        before->data.edi == after->data.edi &&
        before->data.eflags == after->data.eflags &&
        lib_memory_compare(&before->data.es, &after->data.es,
            sizeof(before->data.es)) == 0 &&
        lib_memory_compare(&before->data.cs, &after->data.cs,
            sizeof(before->data.cs)) == 0 &&
        lib_memory_compare(&before->data.ss, &after->data.ss,
            sizeof(before->data.ss)) == 0 &&
        lib_memory_compare(&before->data.ds, &after->data.ds,
            sizeof(before->data.ds)) == 0 &&
        lib_memory_compare(&before->data.fs, &after->data.fs,
            sizeof(before->data.fs)) == 0 &&
        lib_memory_compare(&before->data.gs, &after->data.gs,
            sizeof(before->data.gs)) == 0;
}

static lib_i32 x86_core_soft_test_cpu_bound_check_success(x86_core_base_cpu_profile profile,
    const lib_u8 *code, lib_u8 bytes, const void *pair,
    lib_u8 pair_bytes, lib_u32 index)
{
    x86_core_soft_test_cpu_support_instruction_fixture state;
    x86_core_soft_cpu_registers before, after;
    lib_u8 pair_after[8] = {0};

    x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);
    state.cpu.data.eax = index;
    state.cpu.data.eflags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF |
        X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_SF |
        X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_DF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF;
    lib_memory_copy(state.memory + 0x0400u, pair, pair_bytes);
    before = state.cpu;
    if (x86_core_soft_test_cpu_support_instruction_run(&state, code, bytes, &after) != LIB_STATUS_OK ||
        state.fault.valid || after.data.eip != bytes ||
        !x86_core_soft_test_cpu_bound_same_state(&before, &after)) return 0;
    lib_memory_copy(pair_after, state.memory + 0x0400u, pair_bytes);
    return lib_memory_compare(pair_after, pair, pair_bytes) == 0;
}

static lib_i32 x86_core_soft_test_cpu_bound_test_width_and_attributes(void)
{
    static const lib_u8 word[] = {0x62u,0x06u,0x00u,0x04u};
    static const lib_u8 dword[] = {0x66u,0x62u,0x06u,0x00u,0x04u};
    static const lib_u8 address[] = {
        0x67u,0x62u,0x05u,0x00u,0x04u,0x00u,0x00u
    };
    static const lib_u8 combined[] = {
        0x66u,0x67u,0x62u,0x05u,0x00u,0x04u,0x00u,0x00u
    };
    const lib_i16 pair16[] = {-2,2};
    const lib_i32 pair32[] = {-4,4};
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_80186, X86_CORE_BASE_CPU_PROFILE_80286,
        X86_CORE_BASE_CPU_PROFILE_80386, X86_CORE_BASE_CPU_PROFILE_80486SX
    };
    static const x86_core_base_cpu_profile modern[] = {
        X86_CORE_BASE_CPU_PROFILE_80386, X86_CORE_BASE_CPU_PROFILE_80486SX
    };
    lib_u8 profile;

    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]); ++profile)
        if (!x86_core_soft_test_cpu_bound_check_success(profiles[profile], word, sizeof(word),
            pair16, sizeof(pair16), 0xa1a10001u)) return 0;
    for (profile = 0u; profile < sizeof(modern) / sizeof(modern[0]); ++profile) {
        if (!x86_core_soft_test_cpu_bound_check_success(modern[profile], dword,
                sizeof(dword), pair32, sizeof(pair32), 1u) ||
            !x86_core_soft_test_cpu_bound_check_success(modern[profile], address,
                sizeof(address), pair16, sizeof(pair16), 1u) ||
            !x86_core_soft_test_cpu_bound_check_success(modern[profile], combined,
                sizeof(combined), pair32, sizeof(pair32), 1u) ||
            !x86_core_soft_test_cpu_bound_check_success(modern[profile], word,
                sizeof(word), pair16, sizeof(pair16), 0xfffeu) ||
            !x86_core_soft_test_cpu_bound_check_success(modern[profile], word,
                sizeof(word), pair16, sizeof(pair16), 2u)) return 0;
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_bound_test_segments(x86_core_base_cpu_profile profile)
{
    static const lib_u8 forms[][5] = {
        {0x62u,0x06u,0x10u,0u,0u},
        {0x62u,0x46u,0u,0u,0u},
        {0x2eu,0x62u,0x06u,0x10u,0u},
        {0x26u,0x62u,0x06u,0x10u,0u},
        {0x64u,0x62u,0x06u,0x10u,0u},
        {0x65u,0x62u,0x06u,0x10u,0u}
    };
    static const lib_u8 bytes[] = {4u,3u,5u,5u,5u,5u};
    const lib_i16 pair[] = {-2,2};
    lib_u8 form;

    for (form = 0u; form != 6u; ++form) {
        x86_core_soft_test_cpu_support_instruction_fixture state;
        x86_core_soft_cpu_registers before, after;
        x86_core_soft_cpu_data_sreg *segment;
        const lib_u16 selector = (lib_u16)(0x1000u + form * 0x1000u);
        const lib_u32 base = (lib_u32)selector << 4u;

        x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);
        segment = form == 1u ? &state.cpu.data.ss :
            form == 2u ? &state.cpu.data.cs :
            form == 3u ? &state.cpu.data.es :
            form == 4u ? &state.cpu.data.fs :
            form == 5u ? &state.cpu.data.gs : &state.cpu.data.ds;
        if (x86_core_soft_cpu_execution_load_segment(&state.execution,
                segment, selector) != 0) return 0;
        state.cpu.data.eax = 1u;
        if (form == 1u) state.cpu.data.ebp = 0x10u;
        lib_memory_copy(state.memory + base + 0x10u, pair, sizeof(pair));
        lib_memory_copy(state.memory + state.cpu.data.cs.base,
            forms[form], bytes[form]);
        before = state.cpu;
        x86_core_soft_cpu_execution_refresh(&state.execution);
        after = state.cpu;
        if (state.execution.stop_requested || state.fault.valid ||
            after.data.eip != bytes[form] ||
            !x86_core_soft_test_cpu_bound_same_state(&before, &after) ||
            lib_memory_compare(state.memory + base + 0x10u, pair,
                sizeof(pair)) != 0) return 0;
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_bound_test_sib_ss(x86_core_base_cpu_profile profile)
{
    static const lib_u8 code[] = {0x67u,0x62u,0x44u,0x24u,0x10u};
    const lib_i16 pair[] = {-2,2};
    x86_core_soft_test_cpu_support_instruction_fixture state;
    x86_core_soft_cpu_registers before, after;

    x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);
    if (x86_core_soft_cpu_execution_load_segment(&state.execution,
            &state.cpu.data.ss, 0x1800u) != 0) return 0;
    state.cpu.data.eax = 1u;
    state.cpu.data.esp = 0x8000u;
    lib_memory_copy(state.memory + 0x20010u, pair, sizeof(pair));
    before = state.cpu;
    if (x86_core_soft_test_cpu_support_instruction_run(&state, code, sizeof(code), &after) !=
            LIB_STATUS_OK || state.fault.valid ||
        after.data.eip != sizeof(code) ||
        !x86_core_soft_test_cpu_bound_same_state(&before, &after)) return 0;
    return lib_memory_compare(state.memory + 0x20010u, pair,
        sizeof(pair)) == 0;
}

static lib_i32 x86_core_soft_test_cpu_bound_test_vm86(x86_core_base_cpu_profile profile)
{
    static const lib_u8 code[] = {0x62u,0x06u,0x00u,0x04u};
    const lib_i16 pair[] = {-2,2};
    x86_core_soft_test_cpu_support_instruction_fixture state;
    x86_core_soft_cpu_registers before, after;

    x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);
    state.cpu.data.cr0 |= X86_CORE_BASE_VCPU_CR0_PE;
    state.cpu.data.eflags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_VM | X86_CORE_SOFT_CPU_VCPU_EFLAGS_IOPL |
        X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF;
    state.cpu.data.cs.dpl = 3u;
    state.cpu.data.ds.dpl = 3u;
    state.cpu.data.ss.dpl = 3u;
    state.cpu.data.eax = 1u;
    lib_memory_copy(state.memory + 0x0400u, pair, sizeof(pair));
    before = state.cpu;
    if (x86_core_soft_test_cpu_support_instruction_run(&state, code, sizeof(code), &after) !=
            LIB_STATUS_OK || state.fault.valid ||
        after.data.eip != sizeof(code) ||
        !x86_core_soft_test_cpu_bound_same_state(&before, &after)) return 0;
    return lib_memory_compare(state.memory + 0x0400u, pair,
        sizeof(pair)) == 0;
}

static lib_i32 x86_core_soft_test_cpu_bound_expect_ud(x86_core_base_cpu_profile profile,
    const lib_u8 *code, lib_u8 bytes)
{
    x86_core_soft_test_cpu_support_instruction_fixture state;
    const lib_u8 pair[] = {0xfeu,0xffu,0x02u,0x00u};

    x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);
    lib_memory_copy(state.memory + 0x0400u, pair, sizeof(pair));
    return x86_core_soft_test_cpu_support_instruction_expect_real_fault(&state, code, bytes, 6u) &&
        lib_memory_compare(state.memory + 0x0400u, pair,
            sizeof(pair)) == 0;
}

static lib_i32 x86_core_soft_test_cpu_bound_test_rejections(void)
{
    static const lib_u8 word_register[] = {0x62u,0xc0u};
    static const lib_u8 dword_register[] = {0x66u,0x62u,0xc0u};
    static const lib_u8 locked[] = {0xf0u,0x62u,0x06u,0x00u,0x04u};
    static const lib_u8 prefix[][6] = {
        {0x66u,0x62u,0x06u,0x00u,0x04u,0u},
        {0x67u,0x62u,0x06u,0x00u,0x04u,0u},
        {0x66u,0x67u,0x62u,0x06u,0x00u,0x04u}
    };
    static const x86_core_base_cpu_profile legacy[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286
    };
    static const lib_u8 bare[] = {0x62u,0x06u,0x00u,0x04u};
    static const x86_core_base_cpu_profile modern[] = {
        X86_CORE_BASE_CPU_PROFILE_80386, X86_CORE_BASE_CPU_PROFILE_80486SX
    };
    lib_u8 profile, form;

    for (profile = 0u; profile < sizeof(modern) / sizeof(modern[0]); ++profile) {
        if (!x86_core_soft_test_cpu_bound_expect_ud(modern[profile], word_register, sizeof(word_register)) ||
            !x86_core_soft_test_cpu_bound_expect_ud(modern[profile], dword_register, sizeof(dword_register)) ||
            !x86_core_soft_test_cpu_bound_expect_ud(modern[profile], locked, sizeof(locked))) return 0;
    }
    if (!x86_core_soft_test_cpu_bound_expect_ud(X86_CORE_BASE_CPU_PROFILE_8086, bare, sizeof(bare))) return 0;
    for (profile = 0u; profile != 3u; ++profile)
        for (form = 0u; form != 3u; ++form)
            if (!x86_core_soft_test_cpu_bound_expect_ud(legacy[profile], prefix[form],
                    form == 2u ? 6u : 5u)) return 0;
    return 1;
}

static lib_bool x86_core_soft_test_cpu_bound_test_range(x86_core_base_cpu_profile profile)
{
    static const struct {
        lib_u32 lower, upper, index;
        lib_u8 width;
        lib_bool fault;
    } cases[] = {
        {0xfffeu,2u,0xfffdu,2u,LIB_TRUE}, {0xfffeu,2u,3u,2u,LIB_TRUE},
        {0xfffeu,2u,0xfffeu,2u,LIB_FALSE}, {0xfffeu,2u,2u,2u,LIB_FALSE},
        {0x8000u,0x7fffu,0x8000u,2u,LIB_FALSE}, {2u,0xfffeu,0u,2u,LIB_TRUE},
        {0xfffffffeu,2u,0xfffffffdu,4u,LIB_TRUE},
        {0xfffffffeu,2u,3u,4u,LIB_TRUE},
        {0xfffffffeu,2u,0xfffffffeu,4u,LIB_FALSE},
        {0xfffffffeu,2u,2u,4u,LIB_FALSE},
        {0x80000000u,0x7fffffffu,0x80000000u,4u,LIB_FALSE},
        {2u,0xfffffffeu,0u,4u,LIB_TRUE}
    };

    for (lib_u8 mode = 0u; mode < 10u; ++mode) {
        const lib_bool code32 = mode > 0u && mode < 9u && (mode & 1u) == 0u;

        for (lib_u8 address32 = 0u; address32 < 2u; ++address32) {
            for (lib_size index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index) {
                x86_core_soft_test_cpu_support_instruction_fixture state;
                x86_core_soft_cpu_registers before, after;
                lib_u8 code[8] = {0};
                lib_u8 bytes = 0u;

                x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);
                if (mode == 0u) {
                    const lib_u16 vector[] = {0x300u,0u};

                    lib_memory_copy(state.memory + 5u * 4u, vector, sizeof(vector));
                    state.cpu.data.esp = 0x8000u;
                } else {
                    x86_core_soft_test_cpu_support_instruction_prepare_protected_exception(&state,
                        mode == 9u ? 4u : (lib_u8)((mode - 1u) / 2u));
                    state.cpu.data.ds.dpl = mode == 9u ? 3u : (lib_u8)((mode - 1u) / 2u);
                    state.cpu.data.ds.selector = (lib_u16)(0x10u | state.cpu.data.ds.dpl);
                    lib_memory_copy(state.memory + 0x428u, state.memory + 0x468u, 8u);
                }
                state.cpu.data.cs.seg.exec.defsize = code32;
                state.cpu.data.eax = cases[index].index;
                state.cpu.data.eip = 0x1000u;
                state.cpu.data.eflags |= X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF |
                    X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_DF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF;
                if (code32 != (cases[index].width == 4u)) code[bytes++] = 0x66u;
                if (code32 != address32) code[bytes++] = 0x67u;
                code[bytes++] = 0x62u;
                code[bytes++] = address32 ? 5u : 6u;
                code[bytes++] = 0u;
                code[bytes++] = 0x50u;
                if (address32) {
                    code[bytes++] = 0u;
                    code[bytes++] = 0u;
                }
                lib_memory_copy(state.memory + 0x5000u, &cases[index].lower,
                    cases[index].width);
                lib_memory_copy(state.memory + 0x5000u + cases[index].width,
                    &cases[index].upper, cases[index].width);
                lib_memory_copy(state.memory + 0x1000u, code, bytes);
                before = state.cpu;
                x86_core_soft_cpu_execution_refresh(&state.execution);
                after = state.cpu;
                if (state.execution.stop_requested || state.fault.valid ||
                    x86_core_soft_cpu_is_shutdown(&state.execution) ||
                    state.delivered_exception.valid != cases[index].fault) return LIB_FALSE;
                if (cases[index].fault) {
                    if (state.delivered_exception.exception_mask != X86_CORE_BASE_VCPUINS_EXCEPT_BR ||
                        state.delivered_exception.exception_code != 0u ||
                        state.delivered_exception.point.eip != before.data.eip ||
                        state.delivered_exception.point.cs != before.data.cs.selector ||
                        after.data.eip != 0x300u || after.data.eax != before.data.eax ||
                        after.data.ecx != before.data.ecx || after.data.edx != before.data.edx ||
                        after.data.ebx != before.data.ebx || after.data.ebp != before.data.ebp ||
                        after.data.esi != before.data.esi || after.data.edi != before.data.edi)
                        return LIB_FALSE;
                } else if (after.data.eip != before.data.eip + bytes ||
                    !x86_core_soft_test_cpu_bound_same_state(&before, &after)) return LIB_FALSE;
                if (lib_memory_compare(state.memory + 0x5000u, &cases[index].lower,
                        cases[index].width) != 0 ||
                    lib_memory_compare(state.memory + 0x5000u + cases[index].width,
                        &cases[index].upper, cases[index].width) != 0) return LIB_FALSE;
            }
        }
    }
    return LIB_TRUE;
}

lib_i32 main(void)
{
    if (!x86_core_soft_test_cpu_bound_test_width_and_attributes()) {
        lib_c_fprintf(lib_c_stderr, "BOUND width or address attributes failed\n");
        return 1;
    }
    if (!x86_core_soft_test_cpu_bound_test_rejections()) {
        lib_c_fprintf(lib_c_stderr, "BOUND invalid forms were not #UD\n");
        return 1;
    }
    if (!x86_core_soft_test_cpu_bound_test_range(X86_CORE_BASE_CPU_PROFILE_80386) ||
        !x86_core_soft_test_cpu_bound_test_range(X86_CORE_BASE_CPU_PROFILE_80486SX)) {
        lib_c_fprintf(lib_c_stderr, "BOUND signed range or BR delivery failed\n");
        return 1;
    }
    for (lib_u8 index = 0u; index < 2u; ++index) {
        const x86_core_base_cpu_profile profile = index == 0u ?
            X86_CORE_BASE_CPU_PROFILE_80386 : X86_CORE_BASE_CPU_PROFILE_80486SX;

        if (!x86_core_soft_test_cpu_bound_test_segments(profile) || !x86_core_soft_test_cpu_bound_test_sib_ss(profile) ||
            !x86_core_soft_test_cpu_bound_test_vm86(profile)) {
            lib_c_fprintf(lib_c_stderr, "BOUND segment route failed profile=%u\n", profile);
            return 1;
        }
    }
    lib_c_printf("%s\n", "BOUND-REGISTER-UD:OK");
    return 0;
}
