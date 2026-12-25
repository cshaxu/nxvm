#include "lib/types/memory_interface.h"
#include "support/cpu_outer_return_fixture.h"
#include "lib/types/file_interface.h"
#include "x86-core-soft/cpu/cpu_timing.h"

static lib_bool x86_core_soft_test_cpu_outer_user_code(const x86_core_soft_cpu_data_sreg *segment)
{
    return segment->flagValid && segment->selector == 0x001bu &&
        segment->sregtype == X86_CORE_SOFT_CPU_SREG_CODE && segment->base == X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_USER_CODE_BASE &&
        segment->limit == 0xffffu && segment->dpl == 3u &&
        segment->accessed && segment->seg.executable &&
        !segment->seg.exec.defsize && !segment->seg.exec.conform &&
        segment->seg.exec.readable;
}

static lib_bool x86_core_soft_test_cpu_outer_user_stack(const x86_core_soft_cpu_data_sreg *segment)
{
    return segment->flagValid && segment->selector == 0x0023u &&
        segment->sregtype == X86_CORE_SOFT_CPU_SREG_STACK && segment->base == X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_USER_STACK_BASE &&
        segment->limit == 0xffffu && segment->dpl == 3u &&
        segment->accessed && !segment->seg.executable &&
        segment->seg.data.writable && !segment->seg.data.expdown;
}

static lib_bool x86_core_soft_test_cpu_outer_conforming_user_code(const x86_core_soft_cpu_data_sreg *segment,
    lib_u8 dpl)
{
    return segment->flagValid && segment->selector == 0x001bu &&
        segment->sregtype == X86_CORE_SOFT_CPU_SREG_CODE && segment->base == X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_USER_CODE_BASE &&
        segment->limit == 0xffffu && segment->dpl == dpl &&
        segment->accessed && segment->seg.executable &&
        !segment->seg.exec.defsize && segment->seg.exec.conform &&
        segment->seg.exec.readable;
}

static void x86_core_soft_test_cpu_outer_prepare_return_segments(x86_core_soft_test_cpu_support_instruction_fixture *state,
    x86_core_base_cpu_profile profile)
{
    state->cpu.data.ds = state->cpu.data.ss;
    state->cpu.data.ds.sregtype = X86_CORE_SOFT_CPU_SREG_DATA;
    state->cpu.data.es = state->cpu.data.cs;
    state->cpu.data.es.sregtype = X86_CORE_SOFT_CPU_SREG_DATA;
    state->cpu.data.es.selector = 0x001bu;
    state->cpu.data.es.dpl = 0u;
    state->cpu.data.es.seg.exec.conform = LIB_TRUE;
    if (profile >= X86_CORE_BASE_CPU_PROFILE_80386) {
        state->cpu.data.fs = state->cpu.data.ds;
        state->cpu.data.gs = state->cpu.data.es;
    }
}

static lib_bool x86_core_soft_test_cpu_outer_conforming_returns(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386,
        X86_CORE_BASE_CPU_PROFILE_80486SX
    };
    static const lib_u8 conforming_access[] = {0x9eu,0xfeu};
    static const lib_u8 programs[][1] = {{0xcbu},{0xcfu}};
    static const lib_u32 frames32[][5] = {
        {0x10u,0x1bu,0x1000u,0x23u,0u},
        {0x10u,0x1bu,0x203u,0x1000u,0x23u}
    };
    static const lib_u16 frames16[][5] = {
        {0x10u,0x1bu,0x1000u,0x23u,0u},
        {0x10u,0x1bu,0x203u,0x1000u,0x23u}
    };
    lib_size profile;
    lib_size form;
    lib_size dpl;
    lib_u8 wide;

    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]); ++profile) {
        for (form = 0u; form != sizeof(programs) / sizeof(programs[0]); ++form) {
            for (dpl = 0u; dpl != sizeof(conforming_access) / sizeof(conforming_access[0]);
                    ++dpl) {
                for (wide = 0u; wide <= (profiles[profile] >= X86_CORE_BASE_CPU_PROFILE_80386);
                        ++wide) {
                    x86_core_soft_test_cpu_support_instruction_fixture state;
                    x86_core_soft_cpu_registers after;
                    const lib_size words = form ? 5u : 4u;
                    const lib_size frame_bytes = words * (wide ? 4u : 2u);

                    x86_core_soft_test_cpu_support_outer_return_prepare(&state, profiles[profile]);
                    state.cpu.data.cs.seg.exec.defsize = wide;
                    state.cpu.data.esp = 0x12348000u;
                    state.memory[X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_GDT_BASE + 29u] = conforming_access[dpl];
                    x86_core_soft_test_cpu_outer_prepare_return_segments(&state, profiles[profile]);
                    lib_memory_copy(state.memory + X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_KERNEL_STACK_BASE + 0x8000u,
                        wide ? (const void *)frames32[form] : (const void *)frames16[form],
                        frame_bytes);
                    if (!x86_core_soft_test_cpu_support_instruction_protected_step(&state, programs[form], 1u, &after) ||
                        state.delivered_exception.valid || after.data.eip != 0x10u ||
                        after.data.esp != 0x12341000u ||
                        !x86_core_soft_test_cpu_outer_conforming_user_code(&after.data.cs, dpl ? 3u : 0u) ||
                        !x86_core_soft_test_cpu_outer_user_stack(&after.data.ss) ||
                        after.data.ds.flagValid || !after.data.es.flagValid ||
                        after.data.es.selector != 0x001bu ||
                        (profiles[profile] >= X86_CORE_BASE_CPU_PROFILE_80386 &&
                            (after.data.fs.flagValid || !after.data.gs.flagValid ||
                                after.data.gs.selector != 0x001bu))) return LIB_FALSE;
                }
            }
        }
    }
    return LIB_TRUE;
}

static lib_bool x86_core_soft_test_cpu_outer_nonconforming_dpl_rejection(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386,
        X86_CORE_BASE_CPU_PROFILE_80486SX
    };
    static const lib_u8 programs[][1] = {{0xcbu},{0xcfu}};
    static const lib_u16 frames[][5] = {
        {0x10u,0x1bu,0x1000u,0x23u,0u},
        {0x10u,0x1bu,0x203u,0x1000u,0x23u}
    };
    lib_size profile;
    lib_size form;

    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]); ++profile) {
        for (form = 0u; form != sizeof(programs) / sizeof(programs[0]); ++form) {
            x86_core_soft_test_cpu_support_instruction_fixture state;
            x86_core_soft_cpu_registers before;
            x86_core_soft_cpu_registers after;
            const lib_size words = form ? 5u : 4u;

            x86_core_soft_test_cpu_support_outer_return_prepare(&state, profiles[profile]);
            state.memory[X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_GDT_BASE + 29u] = 0x9au;
            lib_memory_copy(state.memory + X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_KERNEL_STACK_BASE + 0x8000u,
                frames[form], words * sizeof(frames[form][0]));
            before = state.cpu;
            if (!x86_core_soft_test_cpu_support_instruction_protected_step(&state, programs[form], 1u, &after)) return LIB_FALSE;
            x86_core_soft_cpu_execution_refresh(&state.execution);
            after = state.cpu;
            if (state.fault.valid || !state.delivered_exception.valid ||
                state.delivered_exception.exception_mask != X86_CORE_BASE_VCPUINS_EXCEPT_GP ||
                state.delivered_exception.exception_code != 0x0018u ||
                after.data.cs.selector != before.data.cs.selector ||
                after.data.ss.selector != before.data.ss.selector ||
                state.memory[X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_GDT_BASE + 29u] != 0x9au) return LIB_FALSE;
        }
    }
    return LIB_TRUE;
}

static lib_bool x86_core_soft_test_cpu_outer_iret_success(x86_core_base_cpu_profile profile)
{
    static const lib_u8 programs[][3] = {
        {0xcfu,0,0}, {0x67u,0xcfu,0}, {0x66u,0xcfu,0}, {0x66u,0x67u,0xcfu}
    };
    static const lib_u8 bytes[] = {1u,2u,2u,3u};
    static const lib_bool operand16[] = {LIB_FALSE,LIB_FALSE,LIB_TRUE,LIB_TRUE};
    static const lib_bool wide_stack[] = {LIB_FALSE,LIB_TRUE,LIB_FALSE,LIB_TRUE};
    static const lib_u32 frame32[] = {
        0x00000010u, 0x0000001bu, 0x00000203u, 0x00001000u, 0x00000023u
    };
    static const lib_u16 frame16[] = {0x0010u,0x001bu,0x0203u,0x1000u,0x0023u};
    const lib_u8 stack_big = 0x40u;
    lib_size form;

    for (form = 0u; form != sizeof(programs) / sizeof(programs[0]); ++form)
    for (lib_u8 source_cpl = 0u;
         source_cpl < (profile == X86_CORE_BASE_CPU_PROFILE_80486SX ? 3u : 1u); ++source_cpl)
    for (lib_u8 old_bits = 0u;
         old_bits < (profile == X86_CORE_BASE_CPU_PROFILE_80486SX ? 4u : 1u); ++old_bits)
    for (lib_u8 new_bits = 0u;
         new_bits < (profile == X86_CORE_BASE_CPU_PROFILE_80486SX ? 4u : 1u); ++new_bits) {
        x86_core_soft_test_cpu_support_instruction_fixture state;
        x86_core_soft_cpu_registers before;
        x86_core_soft_cpu_registers after;
        lib_u32 return_frame[5];
        const lib_u32 old_virtual = ((old_bits & 1u) ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_VIF : 0u) |
            ((old_bits & 2u) ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_VIP : 0u);
        const lib_u32 new_virtual = ((new_bits & 1u) ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_VIF : 0u) |
            ((new_bits & 2u) ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_VIP : 0u);
        const lib_u32 expected_flags = 0x203u | (source_cpl ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_IOPL : 0u) |
            (operand16[form] || source_cpl ? old_virtual : new_virtual);
        const lib_size frame_bytes = operand16[form] ? sizeof(frame16) : sizeof(frame32);
        lib_u8 frame_before[sizeof(frame32)] = {0};
        lib_u8 frame_after[sizeof(frame32)] = {0};

        x86_core_soft_test_cpu_support_outer_return_prepare(&state, profile);
        state.cpu.data.cs.seg.exec.defsize = LIB_TRUE;
        state.cpu.data.esp = 0x12348000u;
        if (profile == X86_CORE_BASE_CPU_PROFILE_80486SX) {
            state.cpu.data.cs.selector |= source_cpl;
            state.cpu.data.cs.dpl = source_cpl;
            state.cpu.data.ss.selector |= source_cpl;
            state.cpu.data.ss.dpl = source_cpl;
            state.cpu.data.eflags = 0x3202u | old_virtual;
            state.cpu.data.cr4 = X86_CORE_SOFT_CPU_VCPU_CR4_VME;
        }
        lib_memory_copy(return_frame, frame32, sizeof(return_frame));
        return_frame[2] |= new_virtual;
        if (wide_stack[form]) state.memory[X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_GDT_BASE + 38u] = stack_big;
        lib_memory_copy(state.memory + X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_KERNEL_STACK_BASE + 0x8000u,
            operand16[form] ? (const void *)frame16 : (const void *)return_frame, frame_bytes);
        lib_memory_copy(frame_before,
            state.memory + X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_KERNEL_STACK_BASE + 0x8000u, frame_bytes);
        before = state.cpu;
        if (!x86_core_soft_test_cpu_support_instruction_protected_step(&state, programs[form], bytes[form], &after)) return LIB_FALSE;
        lib_memory_copy(frame_after,
            state.memory + X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_KERNEL_STACK_BASE + 0x8000u, frame_bytes);
        if (after.data.eip != 0x10u || after.data.eflags != expected_flags ||
            after.data.cr4 != before.data.cr4 ||
            after.data.esp != (wide_stack[form] ? 0x1000u : 0x12341000u) ||
            !x86_core_soft_test_cpu_outer_user_code(&after.data.cs) || !x86_core_soft_test_cpu_outer_user_stack(&after.data.ss) ||
            after.data.ss.seg.data.big != wide_stack[form] ||
            after.data.eax != before.data.eax || after.data.ecx != before.data.ecx ||
            after.data.edx != before.data.edx || after.data.ebx != before.data.ebx ||
            after.data.ebp != before.data.ebp || after.data.esi != before.data.esi ||
            after.data.edi != before.data.edi ||
            lib_memory_compare(frame_before, frame_after, frame_bytes) != 0) return LIB_FALSE;
    }
    return LIB_TRUE;
}

static lib_bool x86_core_soft_test_cpu_outer_retf_success(x86_core_base_cpu_profile profile)
{
    static const lib_u8 retf[] = {0xcbu};
    static const lib_u32 frame[] = {
        0x00000010u, 0x0000001bu, 0x00001000u, 0x00000023u
    };
    x86_core_soft_test_cpu_support_instruction_fixture state;
    x86_core_soft_cpu_registers before;
    x86_core_soft_cpu_registers after;
    lib_u8 frame_before[sizeof(frame)] = {0};
    lib_u8 frame_after[sizeof(frame)] = {0};

    x86_core_soft_test_cpu_support_outer_return_prepare(&state, profile);
    state.cpu.data.cs.seg.exec.defsize = LIB_TRUE;
    state.cpu.data.esp = 0x12348000u;
    lib_memory_copy(state.memory + X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_KERNEL_STACK_BASE + 0x8000u,
        frame, sizeof(frame));
    lib_memory_copy(frame_before,
        state.memory + X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_KERNEL_STACK_BASE + 0x8000u, sizeof(frame_before));
    before = state.cpu;
    if (!x86_core_soft_test_cpu_support_instruction_protected_step(&state, retf, sizeof(retf), &after)) return LIB_FALSE;
    lib_memory_copy(frame_after,
        state.memory + X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_KERNEL_STACK_BASE + 0x8000u, sizeof(frame_after));
    return after.data.eip == 0x10u && after.data.eflags == before.data.eflags &&
        after.data.esp == 0x12341000u && x86_core_soft_test_cpu_outer_user_code(&after.data.cs) &&
        x86_core_soft_test_cpu_outer_user_stack(&after.data.ss) && after.data.eax == before.data.eax &&
        after.data.ecx == before.data.ecx && after.data.edx == before.data.edx &&
        after.data.ebx == before.data.ebx && after.data.ebp == before.data.ebp &&
        after.data.esi == before.data.esi && after.data.edi == before.data.edi &&
        lib_memory_compare(frame_before, frame_after, sizeof(frame)) == 0;
}

static lib_bool x86_core_soft_test_cpu_outer_retf_immediate(x86_core_base_cpu_profile profile)
{
    static const lib_u8 retf[] = {0xcau,0x04u,0x00u};
    static const lib_u32 frame[] = {
        0x00000010u,0x0000001bu,0u,0x00001000u,0x00000023u
    };
    x86_core_soft_test_cpu_support_instruction_fixture state;
    x86_core_soft_cpu_registers after;

    x86_core_soft_test_cpu_support_outer_return_prepare(&state, profile);
    state.cpu.data.cs.seg.exec.defsize = LIB_TRUE;
    state.cpu.data.esp = 0x12348000u;
    lib_memory_copy(state.memory + X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_KERNEL_STACK_BASE + 0x8000u,
        frame, sizeof(frame));
    if (!x86_core_soft_test_cpu_support_instruction_protected_step(&state, retf, sizeof(retf), &after)) return LIB_FALSE;
    return after.data.eip == 0x10u && after.data.esp == 0x12341004u &&
        x86_core_soft_test_cpu_outer_user_code(&after.data.cs) && x86_core_soft_test_cpu_outer_user_stack(&after.data.ss);
}

static void x86_core_soft_test_cpu_outer_seed_ldt(x86_core_soft_test_cpu_support_instruction_fixture *state)
{
    const lib_u16 ldt_base = 0x500u;

    state->cpu.data.ldtr = (x86_core_soft_cpu_data_sreg){
        .flagValid = LIB_TRUE, .sregtype = X86_CORE_SOFT_CPU_SREG_LDTR, .selector = 0x50u,
        .base = ldt_base, .limit = 39u
    };
    state->cpu.data.ldtr.sys.type = X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_LDT;
    lib_memory_copy(state->memory + ldt_base + 8u,
        state->memory + X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_GDT_BASE + 8u, 32u);
}

static lib_bool x86_core_soft_test_cpu_outer_ldt_returns(void)
{
    static const struct {
        lib_u8 opcode;
        lib_u16 cs;
        lib_u16 ss;
    } cases[] = {
        {0xcbu, 0x1bu, 0x27u},
        {0xcfu, 0x1bu, 0x27u},
        {0xcfu, 0x1fu, 0x23u}
    };
    for (lib_size index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index) {
        x86_core_soft_test_cpu_support_instruction_fixture state;
        x86_core_soft_cpu_registers after;
        const lib_bool iret = cases[index].opcode == 0xcfu;
        const lib_u16 frame[] = {
            0x10u, cases[index].cs, iret ? 0x203u : 0x1000u,
            iret ? 0x1000u : cases[index].ss, cases[index].ss
        };

        x86_core_soft_test_cpu_support_outer_return_prepare(&state, X86_CORE_BASE_CPU_PROFILE_80386);
        x86_core_soft_test_cpu_outer_seed_ldt(&state);
        lib_memory_copy(state.memory + X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_KERNEL_STACK_BASE + 0x8000u,
            frame, (iret ? 5u : 4u) * sizeof(frame[0]));

        if (!x86_core_soft_test_cpu_support_instruction_protected_step(&state, &cases[index].opcode, 1u, &after) ||
            state.delivered_exception.valid || after.data.eip != 0x10u ||
            after.data.cs.selector != cases[index].cs ||
            after.data.cs.base != X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_USER_CODE_BASE ||
            after.data.ss.selector != cases[index].ss ||
            after.data.ss.base != X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_USER_STACK_BASE || after.data.esp != 0x1000u) {
            lib_c_printf("Outer return rejected opcode=%x CS=%x SS=%x\n",
                cases[index].opcode, cases[index].cs, cases[index].ss);
            lib_c_printf("Observed: eip=%x cs=%x/%x ss=%x/%x esp=%x fault=%x/%x delivered=%x/%x\n",
                after.data.eip, after.data.cs.selector, after.data.cs.base, after.data.ss.selector,
                after.data.ss.base, after.data.esp, state.fault.exception_mask, state.fault.exception_code,
                state.delivered_exception.exception_mask, state.delivered_exception.exception_code);
            return LIB_FALSE;
        }
    }
    return LIB_TRUE;
}

static lib_bool x86_core_soft_test_cpu_outer_int_ldt_target(void)
{
    static const lib_u8 code[] = {0xcdu, 0x2fu};
    const lib_u8 vector = code[1];

    for (lib_u8 wide = 0u; wide <= 1u; ++wide) {
        x86_core_soft_test_cpu_support_instruction_fixture state;
        x86_core_soft_cpu_registers after;
        const lib_u8 gate[] = {
            0x10u, 0u, 0x0cu, 0u, 0u, wide ? 0xeeu : 0xe6u, 0u, 0u
        };

        x86_core_soft_test_cpu_support_outer_return_prepare(&state, X86_CORE_BASE_CPU_PROFILE_80386);
        x86_core_soft_test_cpu_outer_seed_ldt(&state);
        state.cpu.data.idtr.limit = (lib_u16)(vector * sizeof(gate) + sizeof(gate) - 1u);
        lib_memory_copy(state.memory + X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_IDT_BASE + vector * sizeof(gate),
            gate, sizeof(gate));
        state.cpu.data.cs.selector = 0x1bu;
        state.cpu.data.cs.base = X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_USER_CODE_BASE;
        state.cpu.data.cs.dpl = 3u;
        state.cpu.data.ss.selector = 0x23u;
        state.cpu.data.ss.base = X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_USER_STACK_BASE;
        state.cpu.data.ss.dpl = 3u;
        if (!x86_core_soft_test_cpu_support_instruction_protected_step(&state, code, sizeof(code), &after) ||
            state.delivered_exception.valid || after.data.cs.selector != 0x0cu ||
            after.data.cs.base != X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_KERNEL_BASE || after.data.eip != 0x10u ||
            after.data.ss.selector != 0x10u ||
            after.data.esp != 0x9000u - (wide ? 20u : 10u)) {
            lib_c_printf("INT 2Fh rejected LDT target, gate width=%u\n", wide ? 32u : 16u);
            return LIB_FALSE;
        }
    }
    return LIB_TRUE;
}

static lib_bool x86_core_soft_test_cpu_outer_iret_nonpresent_stack(x86_core_base_cpu_profile profile)
{
    static const lib_u8 iret[] = {0xcfu};
    static const lib_u32 frame[] = {
        0x00000010u, 0x0000001bu, 0x00000203u, 0x00001000u, 0x00000033u
    };
    x86_core_soft_test_cpu_support_instruction_fixture state;
    x86_core_soft_cpu_registers before;
    x86_core_soft_cpu_registers after;
    lib_u8 frame_before[sizeof(frame)] = {0};
    lib_u8 frame_after[sizeof(frame)] = {0};

    x86_core_soft_test_cpu_support_outer_return_prepare(&state, profile);
    state.cpu.data.cs.seg.exec.defsize = LIB_TRUE;
    state.cpu.data.esp = 0x12348000u;
    lib_memory_copy(state.memory + X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_KERNEL_STACK_BASE + 0x8000u,
        frame, sizeof(frame));
    lib_memory_copy(frame_before,
        state.memory + X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_KERNEL_STACK_BASE + 0x8000u, sizeof(frame_before));
    before = state.cpu;
    const lib_bool completed = x86_core_soft_test_cpu_support_instruction_protected_step(&state, iret, sizeof(iret), &after);
    if (completed) {
        x86_core_soft_cpu_execution_refresh(&state.execution);
        after = state.cpu;
    }
    lib_memory_copy(frame_after,
        state.memory + X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_KERNEL_STACK_BASE + 0x8000u, sizeof(frame_after));
    if (!(!state.fault.valid &&
        state.delivered_exception.valid &&
        (state.delivered_exception.exception_mask & X86_CORE_BASE_VCPUINS_EXCEPT_SS) != 0u &&
        after.data.eip == 0x121u && after.data.esp == before.data.esp - 8u &&
        after.data.cs.selector == before.data.cs.selector &&
        after.data.ss.selector == before.data.ss.selector &&
        lib_memory_compare(frame_before, frame_after, sizeof(frame)) == 0)) {
        return LIB_FALSE;
    }
    return LIB_TRUE;
}

typedef struct x86_core_soft_test_cpu_outer_error_case {
    lib_u16 cs;
    lib_u16 ss;
    lib_u16 error_code;
    lib_u32 exception_mask;
    lib_u16 handler_eip;
} x86_core_soft_test_cpu_outer_error_case;

static lib_bool x86_core_soft_test_cpu_outer_error_delivery(x86_core_base_cpu_profile profile)
{
    static const x86_core_soft_test_cpu_outer_error_case cases[] = {
        {0x002bu,0x0023u,0x0028u,X86_CORE_BASE_VCPUINS_EXCEPT_NP,0x0111u},
        {0x001bu,0x0033u,0x0030u,X86_CORE_BASE_VCPUINS_EXCEPT_SS,0x0121u},
        {0x003bu,0x0023u,0x0038u,X86_CORE_BASE_VCPUINS_EXCEPT_GP,0x0101u}
    };
    static const lib_u8 programs[][1] = {{0xcbu},{0xcfu}};
    lib_size form;
    lib_size index;

    for (form = 0u; form != sizeof(programs) / sizeof(programs[0]); ++form) {
        for (index = 0u; index != sizeof(cases) / sizeof(cases[0]); ++index) {
            const x86_core_soft_test_cpu_outer_error_case *const test = &cases[index];
            x86_core_soft_test_cpu_support_instruction_fixture state;
            x86_core_soft_cpu_registers before;
            x86_core_soft_cpu_registers after;
            lib_u16 retf_frame[] = {0x0010u,test->cs,0x1000u,test->ss};
            lib_u16 iret_frame[] = {0x0010u,test->cs,0x0202u,0x1000u,test->ss};
            const lib_size frame_bytes = form == 0u ? sizeof(retf_frame) :
                sizeof(iret_frame);
            const void *const frame = form == 0u ? (const void *)retf_frame :
                (const void *)iret_frame;
            lib_u8 frame_before[sizeof(iret_frame)] = {0};
            lib_u8 frame_after[sizeof(iret_frame)] = {0};

            x86_core_soft_test_cpu_support_outer_return_prepare(&state, profile);
            lib_memory_copy(state.memory + X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_KERNEL_STACK_BASE + 0x8000u,
                frame, frame_bytes);
            lib_memory_copy(frame_before,
                state.memory + X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_KERNEL_STACK_BASE + 0x8000u, frame_bytes);
            before = state.cpu;
            if (!x86_core_soft_test_cpu_support_instruction_protected_step(&state, programs[form], sizeof(programs[form]),
                    &after)) return LIB_FALSE;
            x86_core_soft_cpu_execution_refresh(&state.execution);
            after = state.cpu;
            lib_memory_copy(frame_after,
                state.memory + X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_KERNEL_STACK_BASE + 0x8000u, frame_bytes);
            if (state.fault.valid || !state.delivered_exception.valid ||
                state.delivered_exception.exception_mask != test->exception_mask ||
                state.delivered_exception.exception_code != test->error_code ||
                after.data.eip != test->handler_eip ||
                after.data.cs.selector != before.data.cs.selector ||
                after.data.ss.selector != before.data.ss.selector ||
                lib_memory_compare(frame_before, frame_after, frame_bytes) != 0)
                return LIB_FALSE;
        }
    }
    return LIB_TRUE;
}

static lib_bool x86_core_soft_test_cpu_outer_iret_rejections(void)
{
    static const x86_core_base_cpu_profile legacy[] = {
        X86_CORE_BASE_CPU_PROFILE_8086,
        X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286
    };
    static const lib_u8 attributes[][3] = {
        {0x66u,0xcfu,0u}, {0x67u,0xcfu,0u}, {0x66u,0x67u,0xcfu}
    };
    static const lib_u8 lock_forms[][4] = {
        {0xf0u,0xcfu,0u,0u}, {0xf0u,0x66u,0xcfu,0u},
        {0xf0u,0x67u,0xcfu,0u}, {0xf0u,0x66u,0x67u,0xcfu}
    };
    static const x86_core_base_cpu_profile modern[] = {
        X86_CORE_BASE_CPU_PROFILE_80386, X86_CORE_BASE_CPU_PROFILE_80486SX
    };
    lib_size index;
    lib_size form;

    for (index = 0u; index != sizeof(legacy) / sizeof(legacy[0]); ++index) {
        for (form = 0u; form != sizeof(attributes) / sizeof(attributes[0]); ++form) {
            x86_core_soft_test_cpu_support_instruction_fixture state;
            const lib_u8 bytes = form == 2u ? 3u : 2u;

            x86_core_soft_test_cpu_support_instruction_prepare(&state, legacy[index]);
            if (!x86_core_soft_test_cpu_support_instruction_expect_real_fault(&state, attributes[form],
                    bytes, 6u))
                return LIB_FALSE;
        }
    }
    for (index = 0u; index < sizeof(modern) / sizeof(modern[0]); ++index) {
        for (form = 0u; form != sizeof(lock_forms) / sizeof(lock_forms[0]); ++form) {
            x86_core_soft_test_cpu_support_instruction_fixture state;
            const lib_u8 bytes = form == 0u ? 2u : form == 3u ? 4u : 3u;

            x86_core_soft_test_cpu_support_instruction_prepare(&state, modern[index]);
            if (!x86_core_soft_test_cpu_support_instruction_expect_real_fault(&state, lock_forms[form],
                    bytes, 6u))
                return LIB_FALSE;
        }
    }
    return LIB_TRUE;
}

static lib_bool x86_core_soft_test_cpu_outer_call_gate_stack(void)
{
    const x86_core_base_cpu_profile profile = X86_CORE_BASE_CPU_PROFILE_80486SX;

    for (lib_u8 code32 = 0u; code32 < 2u; ++code32)
    for (lib_u8 prefixes = 0u; prefixes < 4u; ++prefixes)
    for (lib_u8 stack_big = 0u; stack_big < 2u; ++stack_big)
    for (lib_u8 parameters = 0u; parameters < 2u; ++parameters) {
        x86_core_soft_test_cpu_support_instruction_fixture state;
        x86_core_soft_cpu_registers after;
        const lib_u8 gate[] = {0u,1u,8u,0u,(lib_u8)(parameters * 2u),0xecu,0u,0u};
        const lib_u32 arguments[] = {0x12345678u,0x87654321u};
        const lib_u32 frame_bytes = 16u + parameters * 8u;
        const lib_u32 expected_sp = (stack_big ? 0u : 0x12340000u) | (0x9000u - frame_bytes);
        const lib_bool wide = code32 != ((prefixes & 1u) != 0u);
        lib_u8 code[9], bytes = 0u;
        lib_u32 frame[6] = {0};

        x86_core_soft_test_cpu_support_outer_return_prepare(&state, profile);
        state.cpu.data.gdtr.limit = 0x57u;
        lib_memory_copy(state.memory + X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_GDT_BASE + 0x50u, gate, sizeof(gate));
        state.memory[X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_GDT_BASE + 22u] = stack_big ? 0x40u : 0u;
        state.cpu.data.cs.selector = 0x1bu;
        state.cpu.data.cs.base = X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_USER_CODE_BASE;
        state.cpu.data.cs.dpl = 3u;
        state.cpu.data.cs.seg.exec.defsize = code32;
        state.cpu.data.ss.selector = 0x23u;
        state.cpu.data.ss.base = X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_USER_STACK_BASE;
        state.cpu.data.ss.dpl = 3u;
        state.cpu.data.esp = 0x12348000u;
        lib_memory_copy(state.memory + X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_USER_STACK_BASE + 0x8000u,
            arguments, sizeof(arguments));
        if (prefixes & 1u) code[bytes++] = 0x66u;
        if (prefixes & 2u) code[bytes++] = 0x67u;
        code[bytes++] = 0x9au;
        code[bytes++] = 0u;
        code[bytes++] = 0u;
        if (wide) { code[bytes++] = 0u; code[bytes++] = 0u; }
        code[bytes++] = 0x53u;
        code[bytes++] = 0u;
        if (!x86_core_soft_test_cpu_support_instruction_protected_step(&state, code, bytes, &after) ||
            state.delivered_exception.valid || after.data.eip != 0x100u ||
            after.data.cs.selector != 8u || after.data.ss.selector != 0x10u ||
            after.data.esp != expected_sp || after.data.ss.seg.data.big != stack_big) {
            lib_c_printf("Call gate profile=%u code=%u prefix=%u stack=%u params=%u ip=%x sp=%x expected=%x delivered=%x/%x terminal=%x\n",
                (unsigned)profile, code32, prefixes, stack_big, parameters,
                after.data.eip, after.data.esp, expected_sp,
                state.delivered_exception.exception_mask,
                state.delivered_exception.exception_code, state.fault.exception_mask);
            return LIB_FALSE;
        }
        lib_memory_copy(frame, state.memory + X86_CORE_SOFT_TEST_CPU_SUPPORT_OUTER_KERNEL_STACK_BASE +
            (0x9000u - frame_bytes), frame_bytes);
        lib_u64 nominal_ticks = 0u;
        if (!x86_core_soft_cpu_80486_nominal_instruction_cost(&state.execution, &nominal_ticks,
            x86_core_soft_test_cpu_support_instruction_fixture_prefixes(&state.execution)) ||
            nominal_ticks != (parameters ? 85u : 69u) ||
            state.instructions.data.timing_transfer_type != X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_CALLGATE_32 ||
            state.instructions.data.timing_transfer_parameters != parameters * 2u)
            return LIB_FALSE;
        if (frame[0] != bytes || frame[1] != 0x1bu ||
            frame[2u + parameters * 2u] != 0x12348000u ||
            frame[3u + parameters * 2u] != 0x23u ||
            (parameters && (frame[2] != arguments[0] || frame[3] != arguments[1]))) {
            lib_c_printf("Call gate frame=%x/%x/%x/%x/%x/%x\n",
                frame[0], frame[1], frame[2], frame[3], frame[4], frame[5]);
            return LIB_FALSE;
        }
    }
    return LIB_TRUE;
}

int main(void)
{
    for (x86_core_base_cpu_profile profile = X86_CORE_BASE_CPU_PROFILE_80386;
         profile <= X86_CORE_BASE_CPU_PROFILE_80486SX; ++profile) {
        if (!x86_core_soft_test_cpu_outer_iret_success(profile)) return 1;
        if (!x86_core_soft_test_cpu_outer_retf_success(profile)) return 2;
        if (!x86_core_soft_test_cpu_outer_retf_immediate(profile)) return 3;
        if (!x86_core_soft_test_cpu_outer_iret_nonpresent_stack(profile)) return 4;
        if (!x86_core_soft_test_cpu_outer_error_delivery(profile)) return 5;
    }
    if (!x86_core_soft_test_cpu_outer_call_gate_stack()) return 9;
    if (!x86_core_soft_test_cpu_outer_ldt_returns()) return 10;
    if (!x86_core_soft_test_cpu_outer_int_ldt_target()) return 11;
    if (!x86_core_soft_test_cpu_outer_error_delivery(X86_CORE_BASE_CPU_PROFILE_80286)) return 5;
    if (!x86_core_soft_test_cpu_outer_iret_rejections()) return 6;
    if (!x86_core_soft_test_cpu_outer_conforming_returns()) return 7;
    if (!x86_core_soft_test_cpu_outer_nonconforming_dpl_rejection()) return 8;
    lib_c_printf("%s\n", "CPU-OUTER-RETURN:OK");
    return 0;
}
