#include "lib/types/memory_interface.h"
#include "lib/types/file_interface.h"
#include "support/cpu_instruction_fixture.h"

static lib_i32 x86_core_soft_test_cpu_far_step(x86_core_soft_test_cpu_support_instruction_fixture *state, const lib_u8 *code,
    lib_u8 bytes, x86_core_soft_cpu_registers *after)
{
    state->cpu.data.eip = 0u;
    lib_memory_copy(state->memory + state->cpu.data.cs.base, code, bytes);
    x86_core_soft_cpu_execution_refresh(&state->execution);
    *after = state->cpu;
    return !state->execution.stop_requested && !state->fault.valid;
}

static void x86_core_soft_test_cpu_far_prepare_protected(x86_core_soft_test_cpu_support_instruction_fixture *state,
    x86_core_base_cpu_profile profile)
{
    static const lib_u8 gdt[] = {
        0,0,0,0,0,0,0,0,
        0xffu,0xffu,0,0x20u,0,0x9au,0x40u,0,
        0xffu,0xffu,0,0x30u,0,0x92u,0xcfu,0,
        0xffu,0xffu,0,0x40u,0,0x92u,0x40u,0,
        0xffu,0xffu,0,0x20u,0,0xbau,0,0,
        0xffu,0xffu,0,0x20u,0,0x1au,0,0
    };
    x86_core_soft_cpu_data_sreg *const cs = &state->cpu.data.cs;
    x86_core_soft_cpu_data_sreg *const ds = &state->cpu.data.ds;
    x86_core_soft_cpu_data_sreg *const ss = &state->cpu.data.ss;

    x86_core_soft_test_cpu_support_instruction_prepare(state, profile);
    lib_memory_copy(state->memory + 0x0300u, gdt, sizeof(gdt));
    state->cpu.data.gdtr.base = 0x0300u;
    state->cpu.data.gdtr.limit = (lib_u16)(sizeof(gdt) - 1u);
    state->cpu.data.gdtr.flagValid = LIB_TRUE;
    state->cpu.data.gdtr.sregtype = X86_CORE_SOFT_CPU_SREG_GDTR;
    state->cpu.data.cr0 |= X86_CORE_BASE_VCPU_CR0_PE;
    cs->selector = 0x0008u;
    cs->dpl = 0u;
    cs->base = 0x2000u;
    cs->limit = 0xffffu;
    cs->flagValid = LIB_TRUE;
    cs->sregtype = X86_CORE_SOFT_CPU_SREG_CODE;
    cs->seg.executable = LIB_TRUE;
    cs->seg.exec.defsize = LIB_TRUE;
    cs->seg.exec.readable = LIB_TRUE;
    ds->selector = 0x0010u;
    ds->dpl = 0u;
    ds->base = 0x3000u;
    ds->limit = 0xffffffffu;
    ds->flagValid = LIB_TRUE;
    ds->sregtype = X86_CORE_SOFT_CPU_SREG_DATA;
    ds->seg.executable = LIB_FALSE;
    ds->seg.data.writable = LIB_TRUE;
    *ss = *ds;
    ss->selector = 0x0018u;
    ss->base = 0x4000u;
    ss->sregtype = X86_CORE_SOFT_CPU_SREG_STACK;
    ss->limit = 0xffffu;
    ss->seg.data.big = LIB_TRUE;
    ss->seg.data.expdown = LIB_FALSE;
    state->cpu.data.esp = 0x8000u;
}

static lib_i32 x86_core_soft_test_cpu_far_expect_protected_fault(x86_core_soft_test_cpu_support_instruction_fixture *state,
    const lib_u8 *code, lib_u8 bytes, lib_u32 exception, const x86_core_soft_cpu_registers *before)
{
    x86_core_soft_cpu_registers after;

    (void)exception;
    state->cpu.data.idtr.limit = 0x17u;
    state->cpu.data.eip = 0u;
    lib_memory_copy(state->memory + state->cpu.data.cs.base, code, bytes);
    x86_core_soft_cpu_execution_refresh(&state->execution);
    after = state->cpu;
    return x86_core_soft_cpu_is_shutdown(&state->execution) &&
        !state->execution.stop_requested && !state->fault.valid &&
        state->delivered_exception.valid &&
        state->delivered_exception.exception_mask == X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN &&
        after.data.eip == before->data.eip && after.data.esp == before->data.esp &&
        after.data.eflags == before->data.eflags &&
        after.data.cs.selector == before->data.cs.selector &&
        after.data.cs.base == before->data.cs.base &&
        after.data.cs.limit == before->data.cs.limit &&
        after.data.cs.seg.executable == before->data.cs.seg.executable &&
        after.data.cs.seg.exec.conform == before->data.cs.seg.exec.conform &&
        after.data.cs.seg.exec.defsize == before->data.cs.seg.exec.defsize;
}

static lib_i32 x86_core_soft_test_cpu_far_test_protected_forms(x86_core_base_cpu_profile profile)
{
    static const lib_u8 jmp32[] = {0xeau,7u,0u,0u,0u,8u,0u,0xf4u};
    static const lib_u8 jmp16[] = {0x66u,0xeau,6u,0u,8u,0u,0xf4u};
    static const lib_u8 call32[] = {
        0x9au,10u,0u,0u,0u,8u,0u,0xb0u,0xa5u,0xf4u,0xcbu
    };
    static const lib_u8 call16[] = {
        0x66u,0x9au,9u,0u,8u,0u,0xb0u,0xa5u,0xf4u,0x66u,0xcbu
    };
    static const lib_u8 indirect_jmp[] = {0xffu,0x2du,0u,1u,0u,0u,0xf4u};
    static const lib_u8 indirect_call[] = {
        0xffu,0x1du,0u,1u,0u,0u,0xb0u,0xa5u,0xf4u,0xcbu
    };
    const lib_u8 *const jumps[] = {jmp32, jmp16};
    const lib_u8 jump_sizes[] = {sizeof(jmp32), sizeof(jmp16)};
    const lib_u8 *const calls[] = {call32, call16};
    const lib_u8 call_sizes[] = {sizeof(call32), sizeof(call16)};
    x86_core_soft_test_cpu_support_instruction_fixture state;
    x86_core_soft_cpu_registers before;
    x86_core_soft_cpu_registers after;

    for (lib_size index = 0u; index < 2u; ++index) {
        x86_core_soft_test_cpu_far_prepare_protected(&state, profile);
        if (!x86_core_soft_test_cpu_far_step(&state, jumps[index], jump_sizes[index], &after) ||
            after.data.cs.selector != 8u || after.data.eip != 7u - index) {
            lib_c_fprintf(lib_c_stderr, "protected jump %u cs=%u ip=%u fault=%u\n", (unsigned)index,
                (unsigned)after.data.cs.selector, (unsigned)after.data.eip,
                (unsigned)state.fault.exception_mask);
            return 0;
        }
    }
    for (lib_size index = 0u; index < 2u; ++index) {
        x86_core_soft_test_cpu_far_prepare_protected(&state, profile);
        before = state.cpu;
        if (!x86_core_soft_test_cpu_far_step(&state, calls[index], call_sizes[index], &after) ||
            after.data.eip != 10u - index || after.data.esp >= before.data.esp) {
            lib_c_fprintf(lib_c_stderr, "protected call %u ip=%u sp=%u fault=%u\n", (unsigned)index,
                (unsigned)after.data.eip, (unsigned)after.data.esp,
                (unsigned)state.fault.exception_mask);
            return 0;
        }
        x86_core_soft_cpu_execution_refresh(&state.execution);
        after = state.cpu;
        if (state.execution.stop_requested || state.fault.valid ||
            after.data.eip != 7u - index || after.data.esp != before.data.esp) {
            lib_c_fprintf(lib_c_stderr, "protected return %u ip=%u sp=%u fault=%u\n", (unsigned)index,
                (unsigned)after.data.eip, (unsigned)after.data.esp,
                (unsigned)state.fault.exception_mask);
            return 0;
        }
        x86_core_soft_cpu_execution_refresh(&state.execution);
        after = state.cpu;
        if (state.execution.stop_requested || state.fault.valid ||
            after.data.eax != 0xa5u) return 0;
    }
    x86_core_soft_test_cpu_far_prepare_protected(&state, profile);
    lib_memory_copy(state.memory + state.cpu.data.ds.base + 0x0100u,
        (const lib_u8[]){6u,0u,0u,0u,8u,0u}, 6u);
    if (!x86_core_soft_test_cpu_far_step(&state, indirect_jmp, sizeof(indirect_jmp), &after) ||
        after.data.cs.selector != 8u || after.data.eip != 6u) {
        lib_c_fprintf(lib_c_stderr, "%s", "protected indirect jump\n");
        return 0;
    }
    x86_core_soft_test_cpu_far_prepare_protected(&state, profile);
    lib_memory_copy(state.memory + state.cpu.data.ds.base + 0x0100u,
        (const lib_u8[]){9u,0u,0u,0u,8u,0u}, 6u);
    before = state.cpu;
    if (!x86_core_soft_test_cpu_far_step(&state, indirect_call, sizeof(indirect_call), &after) ||
        after.data.eip != 9u || after.data.esp >= before.data.esp) {
        lib_c_fprintf(lib_c_stderr, "%s", "protected indirect call\n");
        return 0;
    }
    x86_core_soft_cpu_execution_refresh(&state.execution);
    after = state.cpu;
    if (state.execution.stop_requested || state.fault.valid || after.data.eip != 6u ||
        after.data.esp != before.data.esp) {
        lib_c_fprintf(lib_c_stderr, "%s", "protected indirect return\n");
        return 0;
    }
    x86_core_soft_cpu_execution_refresh(&state.execution);
    after = state.cpu;
    if (state.execution.stop_requested || state.fault.valid || after.data.eax != 0xa5u) return 0;
    x86_core_soft_test_cpu_far_prepare_protected(&state, profile);
    lib_memory_copy(state.memory + state.cpu.data.ss.base + state.cpu.data.esp,
        (const lib_u8[]){0u,0u,0u,0u,0x20u,0u,0u,0u}, 8u);
    before = state.cpu;
    if (!x86_core_soft_test_cpu_far_expect_protected_fault(&state, (const lib_u8[]){0xcbu}, 1u,
            X86_CORE_BASE_VCPUINS_EXCEPT_DF, &before)) {
        lib_c_fprintf(lib_c_stderr, "%s", "protected dpl fault\n");
        return 0;
    }
    if (state.memory[0x0325u] != 0xbau) return 0;
    x86_core_soft_test_cpu_far_prepare_protected(&state, profile);
    lib_memory_copy(state.memory + state.cpu.data.ss.base + state.cpu.data.esp,
        (const lib_u8[]){0u,0u,0u,0u,0x28u,0u,0u,0u}, 8u);
    before = state.cpu;
    if (!x86_core_soft_test_cpu_far_expect_protected_fault(&state, (const lib_u8[]){0xcbu}, 1u,
            X86_CORE_BASE_VCPUINS_EXCEPT_DF, &before)) {
        lib_c_fprintf(lib_c_stderr, "%s", "protected np fault\n");
        return 0;
    }
    if (state.memory[0x032du] != 0x1au) return 0;
    x86_core_soft_test_cpu_far_prepare_protected(&state, profile);
    before = state.cpu;
    if (!x86_core_soft_test_cpu_far_expect_protected_fault(&state, (const lib_u8[]){0xffu,0xd8u}, 2u,
            X86_CORE_BASE_VCPUINS_EXCEPT_UD, &before)) {
        lib_c_fprintf(lib_c_stderr, "%s", "protected reserved d8\n");
        return 0;
    }
    x86_core_soft_test_cpu_far_prepare_protected(&state, profile);
    before = state.cpu;
    if (!x86_core_soft_test_cpu_far_expect_protected_fault(&state, (const lib_u8[]){0xffu,0xe8u}, 2u,
            X86_CORE_BASE_VCPUINS_EXCEPT_UD, &before)) {
        lib_c_fprintf(lib_c_stderr, "%s", "protected reserved e8\n");
        return 0;
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_far_test_real_near_control(x86_core_base_cpu_profile profile)
{
    static const lib_u8 jump_near[] = {0xe9u,2u,0u,0xb0u,0u,0xf4u};
    static const lib_u8 jump_short[] = {0xebu,2u,0xb0u,0u,0xf4u};
    static const lib_u8 call_near[] = {0xe8u,3u,0u,0xb0u,0xa5u,0xf4u,0xc3u};
    static const lib_u8 call_indirect[] = {
        0xb8u,8u,0u,0xffu,0xd0u,0xb0u,0xa5u,0xf4u,0xc3u
    };
    static const lib_u8 jump_indirect[] = {
        0xb8u,5u,0u,0xffu,0xe0u,0xb0u,0xa5u,0xf4u
    };
    static const lib_u8 call_indirect_memory[] = {
        0xffu,0x16u,0u,1u,0xb0u,0xa5u,0xf4u,0xc3u
    };
    static const lib_u8 jump_indirect_memory[] = {
        0xffu,0x26u,0u,1u,0xb0u,0xa5u,0xf4u
    };
    static const lib_u8 return_immediate[] = {0xc2u,2u,0u,0xf4u};
    x86_core_soft_test_cpu_support_instruction_fixture state;
    x86_core_soft_cpu_registers before;
    x86_core_soft_cpu_registers after;

    x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);
    before = state.cpu;
    if (!x86_core_soft_test_cpu_support_instruction_run_steps(&state, jump_near, sizeof(jump_near), 2u, &after) ||
        after.data.ip != sizeof(jump_near) || after.data.ax != before.data.ax ||
        after.data.sp != before.data.sp || after.data.eflags != before.data.eflags) return 0;
    x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);
    before = state.cpu;
    if (!x86_core_soft_test_cpu_support_instruction_run_steps(&state, jump_short, sizeof(jump_short), 2u, &after) ||
        after.data.ip != sizeof(jump_short) || after.data.ax != before.data.ax ||
        after.data.sp != before.data.sp || after.data.eflags != before.data.eflags) return 0;
    x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);
    before = state.cpu;
    if (!x86_core_soft_test_cpu_support_instruction_run_steps(&state, call_near, sizeof(call_near), 3u, &after) ||
        after.data.al != 0xa5u || after.data.sp != before.data.sp ||
        after.data.eflags != before.data.eflags) return 0;
    x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);
    before = state.cpu;
    if (!x86_core_soft_test_cpu_support_instruction_run_steps(&state, call_indirect, sizeof(call_indirect), 4u, &after) ||
        after.data.al != 0xa5u || after.data.sp != before.data.sp ||
        after.data.eflags != before.data.eflags) return 0;
    x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);
    before = state.cpu;
    if (!x86_core_soft_test_cpu_support_instruction_run_steps(&state, jump_indirect, sizeof(jump_indirect), 3u, &after) ||
        after.data.al != 0xa5u || after.data.sp != before.data.sp ||
        after.data.eflags != before.data.eflags) return 0;
    x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);
    lib_memory_copy(state.memory + 0x0100u, (const lib_u8[]){7u,0u}, 2u);
    before = state.cpu;
    if (!x86_core_soft_test_cpu_support_instruction_run_steps(&state, call_indirect_memory, sizeof(call_indirect_memory), 3u,
            &after) || after.data.al != 0xa5u || after.data.sp != before.data.sp ||
        after.data.eflags != before.data.eflags) return 0;
    x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);
    lib_memory_copy(state.memory + 0x0100u, (const lib_u8[]){4u,0u}, 2u);
    before = state.cpu;
    if (!x86_core_soft_test_cpu_support_instruction_run_steps(&state, jump_indirect_memory, sizeof(jump_indirect_memory), 2u,
            &after) || after.data.al != 0xa5u || after.data.sp != before.data.sp ||
        after.data.eflags != before.data.eflags) return 0;
    x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);
    state.cpu.data.sp = 0x8000u;
    lib_memory_copy(state.memory + 0x8000u, (const lib_u8[]){3u,0u}, 2u);
    before = state.cpu;
    return x86_core_soft_test_cpu_far_step(&state, return_immediate, sizeof(return_immediate), &after) &&
        after.data.ip == 3u && after.data.sp == before.data.sp + 4u &&
        after.data.eflags == before.data.eflags;
}

static lib_i32 x86_core_soft_test_cpu_far_test_real_mode(x86_core_base_cpu_profile profile)
{
    static const lib_u8 jump[] = {0xeau,0u,0u,0u,1u};
    static const lib_u8 call[] = {0x9au,0u,0u,0u,1u};
    static const lib_u8 retf[] = {0xcbu};
    static const lib_u8 retf_immediate[] = {0xcau,2u,0u};
    static const lib_u8 indirect_jump[] = {0xffu,0x2eu,0u,1u};
    static const lib_u8 indirect_jump_boundary[] = {0xffu,0x2eu,0xfeu,0xffu};
    static const lib_u8 indirect_call[] = {0xffu,0x1eu,0u,1u};
    static const lib_u8 reserved[][2] = {
        {0xffu,0xd8u}, {0xffu,0xe8u}, {0xffu,0xf8u}
    };
    x86_core_soft_test_cpu_support_instruction_fixture state;
    x86_core_soft_cpu_registers after;
    lib_size index;

    x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);
    if (!x86_core_soft_test_cpu_far_step(&state, jump, sizeof(jump), &after) ||
        after.data.cs.selector != 0x100u || after.data.cs.base != 0x1000u) return 0;
    x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);
    state.cpu.data.esp = 0x8000u;
    if (!x86_core_soft_test_cpu_far_step(&state, call, sizeof(call), &after) ||
        after.data.cs.selector != 0x100u || after.data.sp != 0x7ffcu) return 0;
    state.memory[0x1000u] = retf[0u];
    x86_core_soft_cpu_execution_refresh(&state.execution);
    after = state.cpu;
    if (state.execution.stop_requested || state.fault.valid ||
        after.data.cs.selector != 0u || after.data.sp != 0x8000u) return 0;
    x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);
    state.cpu.data.esp = 0x8000u;
    if (!x86_core_soft_test_cpu_far_step(&state, call, sizeof(call), &after) ||
        after.data.cs.selector != 0x100u || after.data.sp != 0x7ffcu) return 0;
    lib_memory_copy(state.memory + 0x1000u, retf_immediate, sizeof(retf_immediate));
    x86_core_soft_cpu_execution_refresh(&state.execution);
    after = state.cpu;
    if (state.execution.stop_requested || state.fault.valid ||
        after.data.cs.selector != 0u || after.data.sp != 0x8002u) return 0;
    x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);
    lib_memory_copy(state.memory + 0x0100u, (const lib_u8[]){0u,0u,0u,1u}, 4u);
    if (!x86_core_soft_test_cpu_far_step(&state, indirect_jump, sizeof(indirect_jump), &after) ||
        after.data.cs.selector != 0x100u || after.data.cs.base != 0x1000u) return 0;
    x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);
    /* Separate DS from CS so wrapped pointer bytes cannot alias the opcode.
     * Early CPUs wrap the second word; 286 and later reject the full four-byte span. */
    state.cpu.data.ds.base = 0x10000u;
    lib_memory_copy(state.memory + 0x1fffeu, (const lib_u8[]){0u,0u}, 2u);
    lib_memory_copy(state.memory + 0x10000u, (const lib_u8[]){0u,2u}, 2u);
    if (profile < X86_CORE_BASE_CPU_PROFILE_80286) {
        if (!x86_core_soft_test_cpu_far_step(&state, indirect_jump_boundary, sizeof(indirect_jump_boundary), &after) ||
            after.data.cs.selector != 0x200u || after.data.cs.base != 0x2000u) return 0;
    } else {
        if (!x86_core_soft_test_cpu_support_instruction_expect_real_fault(&state, indirect_jump_boundary,
                sizeof(indirect_jump_boundary), 13u)) return 0;
    }
    x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);
    state.cpu.data.esp = 0x8000u;
    lib_memory_copy(state.memory + 0x0100u, (const lib_u8[]){0u,0u,0u,1u}, 4u);
    if (!x86_core_soft_test_cpu_far_step(&state, indirect_call, sizeof(indirect_call), &after) ||
        after.data.cs.selector != 0x100u || after.data.sp != 0x7ffcu) return 0;
    state.memory[0x1000u] = retf[0u];
    x86_core_soft_cpu_execution_refresh(&state.execution);
    after = state.cpu;
    if (state.execution.stop_requested || state.fault.valid ||
        after.data.cs.selector != 0u || after.data.sp != 0x8000u) return 0;
    x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);
    for (index = 0u; index < sizeof(reserved) / sizeof(reserved[0]); ++index) {
        if (!x86_core_soft_test_cpu_support_instruction_expect_real_fault(&state, reserved[index],
                sizeof(reserved[index]), 6u)) return 0;
        x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);
    }
    return 1;
}

int main(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386,
        X86_CORE_BASE_CPU_PROFILE_80486SX
    };
    if (!x86_core_soft_test_cpu_far_test_protected_forms(X86_CORE_BASE_CPU_PROFILE_80386) ||
        !x86_core_soft_test_cpu_far_test_protected_forms(X86_CORE_BASE_CPU_PROFILE_80486SX)) {
        lib_c_fprintf(lib_c_stderr, "%s", "protected\n");
        return 1;
    }
    for (lib_size index = 0u; index < sizeof(profiles) / sizeof(profiles[0]);
        ++index) {
        if (!x86_core_soft_test_cpu_far_test_real_mode(profiles[index]) ||
            !x86_core_soft_test_cpu_far_test_real_near_control(profiles[index])) {
            lib_c_fprintf(lib_c_stderr, "real profile %u\n", (unsigned)profiles[index]);
            return 1;
        }
    }
    lib_c_printf("%s\n", "M5::CONTROL-TRANSFER:OK");
    lib_c_printf("%s\n", "FAR-RETURN-PROFILES:OK");
    lib_c_printf("%s\n", "CPU-CONTROL-TRANSFER-FAR:OK");
    return 0;
}
