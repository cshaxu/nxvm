#include "lib/types/memory_interface.h"
#include "support/cpu_instruction_fixture.h"
#include "lib/types/file_interface.h"

static lib_i32 x86_core_soft_test_cpu_debug_state_same(const x86_core_soft_cpu_registers *before, const x86_core_soft_cpu_registers *after)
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
        before->data.dr0 == after->data.dr0 &&
        before->data.dr1 == after->data.dr1 &&
        before->data.dr2 == after->data.dr2 &&
        before->data.dr3 == after->data.dr3 &&
        before->data.dr6 == after->data.dr6 &&
        before->data.dr7 == after->data.dr7;
}

static lib_u32 *x86_core_soft_test_cpu_debug_state_dr(x86_core_soft_cpu_registers *cpu, lib_u8 index)
{
    switch (index) {
    case 0: return &cpu->data.dr0;
    case 1: return &cpu->data.dr1;
    case 2: return &cpu->data.dr2;
    case 3: return &cpu->data.dr3;
    case 6: return &cpu->data.dr6;
    case 7: return &cpu->data.dr7;
    default: return LIB_NULL;
    }
}

static lib_i32 x86_core_soft_test_cpu_debug_state_run(x86_core_soft_test_cpu_support_instruction_fixture *fixture,
    const lib_u8 *code, lib_u8 bytes, x86_core_soft_cpu_registers *after)
{
    lib_u8 steps;

    lib_memory_copy(fixture->memory, code, bytes);
    for (steps = 0u; steps != 16u && fixture->cpu.data.eip < bytes &&
        !fixture->execution.stop_requested; ++steps)
        x86_core_soft_cpu_execution_refresh(&fixture->execution);
    *after = fixture->cpu;
    return fixture->cpu.data.eip >= bytes && !fixture->execution.stop_requested &&
        !fixture->fault.valid;
}

static lib_i32 x86_core_soft_test_cpu_debug_state_fault(x86_core_soft_test_cpu_support_instruction_fixture *fixture,
    const lib_u8 *code, lib_u8 bytes, lib_u32 exception, x86_core_soft_cpu_registers *after)
{
    (void)x86_core_soft_test_cpu_support_instruction_run(fixture, code, bytes, after);
    /* This protected fixture has no handlers: UD/GP entry causes GP,
     * another failed GP entry requires DF, whose entry is absent as well. */
    if (fixture->execution.cpu_profile >= X86_CORE_BASE_CPU_PROFILE_80286 &&
        (fixture->cpu.data.cr0 & X86_CORE_BASE_VCPU_CR0_PE) != 0u &&
        (exception == X86_CORE_BASE_VCPUINS_EXCEPT_GP || exception == X86_CORE_BASE_VCPUINS_EXCEPT_UD))
        return x86_core_soft_cpu_is_shutdown(&fixture->execution) &&
            fixture->delivered_exception.valid &&
            fixture->delivered_exception.exception_mask == X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN &&
            !fixture->execution.stop_requested && !fixture->fault.valid;
    return (fixture->execution.stop_requested && fixture->fault.valid &&
        (fixture->fault.exception_mask & exception) != 0u) ||
        (fixture->instructions.data.except & exception) != 0u;
}

static lib_i32 x86_core_soft_test_cpu_debug_state_test_mov_dr(void)
{
    static const lib_u8 indices[] = {0u,1u,2u,3u,6u,7u};
    static const lib_u8 rejected[][3] = {
        {0x0fu,0x21u,0xe0u}, {0x0fu,0x23u,0xe8u},
        {0x0fu,0x21u,0x00u}, {0x0fu,0x23u,0x00u}
    };
    static const lib_u8 prefixes[][2] = {
        {0x66u,0u}, {0x67u,0u}, {0x66u,0x67u}
    };
    static const lib_u8 lock[][4] = {
        {0xf0u,0x0fu,0x21u,0xc0u}, {0xf0u,0x0fu,0x23u,0xc1u}
    };
    lib_size index;

    for (index = 0u; index != 6u; ++index) {
        x86_core_soft_test_cpu_support_instruction_fixture fixture;
        lib_u8 code[] = {0x0fu,0x23u,(lib_u8)(0xc1u | (indices[index] << 3u)),
            0x0fu,0x21u,(lib_u8)(0xc0u | (indices[index] << 3u))};
        x86_core_soft_cpu_registers before, after;
        const lib_u32 value = 0x10203040u + (lib_u32)indices[index];

        x86_core_soft_test_cpu_support_instruction_prepare(&fixture, X86_CORE_BASE_CPU_PROFILE_80386);
        fixture.cpu.data.ecx = value;
        fixture.cpu.data.eax = 0xaabbccddu;
        before = fixture.cpu;
        if (!x86_core_soft_test_cpu_debug_state_run(&fixture, code, sizeof(code), &after) ||
            after.data.eip != sizeof(code) || after.data.eax != value ||
            *x86_core_soft_test_cpu_debug_state_dr(&after, indices[index]) != value ||
            after.data.ecx != before.data.ecx || after.data.eflags !=
            before.data.eflags) return 0;
    }
    for (index = 0u; index != 4u; ++index) {
        x86_core_soft_test_cpu_support_instruction_fixture fixture;
        x86_core_soft_cpu_registers before, after;

        x86_core_soft_test_cpu_support_instruction_prepare(&fixture, X86_CORE_BASE_CPU_PROFILE_80386);
        x86_core_soft_test_cpu_support_instruction_enter_protected(&fixture, 0u, LIB_FALSE);
        fixture.cpu.data.eax = 0xaabbccddu;
        fixture.cpu.data.ecx = 0x11223344u;
        fixture.cpu.data.dr0 = 0x55667788u;
        fixture.cpu.data.dr7 = 0x99aabbccu;
        before = fixture.cpu;
        if (!x86_core_soft_test_cpu_debug_state_fault(&fixture, rejected[index], sizeof(rejected[index]),
                X86_CORE_BASE_VCPUINS_EXCEPT_UD, &after) || !x86_core_soft_test_cpu_debug_state_same(&before,
                &after)) return 0;
    }
    for (index = 0u; index != 3u; ++index) {
        x86_core_soft_test_cpu_support_instruction_fixture fixture;
        lib_u8 code[8u] = {0u};
        const lib_u8 prefix_bytes = prefixes[index][1] == 0u ? 1u : 2u;
        x86_core_soft_cpu_registers before, after;

        code[0] = prefixes[index][0];
        if (prefix_bytes == 2u) code[1] = prefixes[index][1];
        code[prefix_bytes] = 0x0fu;
        code[prefix_bytes + 1u] = 0x23u;
        code[prefix_bytes + 2u] = 0xc1u;
        code[prefix_bytes + 3u] = 0x0fu;
        code[prefix_bytes + 4u] = 0x21u;
        code[prefix_bytes + 5u] = 0xc0u;
        x86_core_soft_test_cpu_support_instruction_prepare(&fixture, X86_CORE_BASE_CPU_PROFILE_80386);
        fixture.cpu.data.ecx = 0x5a5aa5a5u;
        before = fixture.cpu;
        if (!x86_core_soft_test_cpu_debug_state_run(&fixture, code, prefix_bytes + 6u, &after) ||
            after.data.eax != before.data.ecx || after.data.dr0 !=
            before.data.ecx || after.data.eflags != before.data.eflags) return 0;
    }
    for (index = 0u; index != 2u; ++index) {
        x86_core_soft_test_cpu_support_instruction_fixture fixture;
        static const lib_u8 mov_dr[] = {0x0fu,0x21u,0xc0u};
        x86_core_soft_cpu_registers before, after;

        x86_core_soft_test_cpu_support_instruction_prepare(&fixture, X86_CORE_BASE_CPU_PROFILE_80386);
        x86_core_soft_test_cpu_support_instruction_enter_protected(&fixture, 3u, index != 0u);
        fixture.cpu.data.eax = 0xaabbccddu;
        fixture.cpu.data.dr0 = 0x55667788u;
        before = fixture.cpu;
        if (!x86_core_soft_test_cpu_debug_state_fault(&fixture, mov_dr, sizeof(mov_dr),
                X86_CORE_BASE_VCPUINS_EXCEPT_GP, &after) || !x86_core_soft_test_cpu_debug_state_same(&before,
                &after)) return 0;
    }
    for (index = 0u; index != 2u; ++index) {
        x86_core_soft_test_cpu_support_instruction_fixture fixture;
        x86_core_soft_cpu_registers before, after;

        x86_core_soft_test_cpu_support_instruction_prepare(&fixture, X86_CORE_BASE_CPU_PROFILE_80386);
        x86_core_soft_test_cpu_support_instruction_enter_protected(&fixture, 0u, LIB_FALSE);
        fixture.cpu.data.eax = 0xaabbccddu;
        fixture.cpu.data.ecx = 0x11223344u;
        fixture.cpu.data.dr0 = 0x55667788u;
        before = fixture.cpu;
        if (!x86_core_soft_test_cpu_debug_state_fault(&fixture, lock[index], sizeof(lock[index]),
                X86_CORE_BASE_VCPUINS_EXCEPT_UD, &after) || !x86_core_soft_test_cpu_debug_state_same(&before,
                &after)) return 0;
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_debug_state_test_debug_exceptions(x86_core_base_cpu_profile profile)
{
    static const lib_u8 nop[] = {0x90u};
    const lib_u32 initial_dr6 = profile == X86_CORE_BASE_CPU_PROFILE_80486SX ?
        0xffff0ff0u : 0u;
    {
        x86_core_soft_test_cpu_support_instruction_fixture fixture;
        x86_core_soft_cpu_registers after;

        x86_core_soft_test_cpu_support_instruction_prepare(&fixture, profile);
        fixture.cpu.data.dr0 = 0u;
        fixture.cpu.data.dr7 = 0x00000001u;
        if (x86_core_soft_test_cpu_support_instruction_run(&fixture, nop, sizeof(nop), &after) !=
                LIB_STATUS_OK || fixture.fault.valid ||
            (after.data.dr6 & 1u) == 0u)
            return 0;
    }
    {
        x86_core_soft_test_cpu_support_instruction_fixture fixture;
        x86_core_soft_cpu_registers after;

        x86_core_soft_test_cpu_support_instruction_prepare(&fixture, profile);
        fixture.cpu.data.eflags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF;
        fixture.cpu.data.dr0 = 0u;
        fixture.cpu.data.dr7 = 0x00000001u;
        if (x86_core_soft_test_cpu_support_instruction_run(&fixture, nop, sizeof(nop), &after) !=
                LIB_STATUS_OK || fixture.fault.valid ||
            (after.data.eflags & X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF) != 0u || after.data.dr6 != initial_dr6)
            return 0;
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_debug_state_test_data_breakpoints(x86_core_base_cpu_profile profile)
{
    static const lib_u8 read[] = {0xa1u,0x00u,0x10u};
    static const lib_u8 write[] = {0xc6u,0x06u,0x00u,0x10u,0x5au};
    static const lib_u8 source[] = {0x5au,0x34u,0x56u,0x78u};
    x86_core_soft_test_cpu_support_instruction_fixture fixture;
    x86_core_soft_cpu_registers after;

    x86_core_soft_test_cpu_support_instruction_prepare(&fixture, profile);
    lib_memory_copy(fixture.memory + 0x1000u, source, sizeof(source));
    fixture.cpu.data.dr0 = 0x1001u;
    fixture.cpu.data.dr1 = 0x1001u;
    fixture.cpu.data.dr7 = 0x00ff0008u;
    if (x86_core_soft_test_cpu_support_instruction_run(&fixture, read, sizeof(read), &after) !=
            LIB_STATUS_OK || fixture.fault.valid ||
        (after.data.dr6 & 3u) != 3u || (after.data.eax & 0xffffu) != 0x345au)
        return 0;

    x86_core_soft_test_cpu_support_instruction_prepare(&fixture, profile);
    fixture.cpu.data.eflags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_TF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF |
        X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF;
    fixture.cpu.data.dr0 = 0x1000u;
    fixture.cpu.data.dr7 = 0x00010101u;
    if (x86_core_soft_test_cpu_support_instruction_run(&fixture, write, sizeof(write), &after) !=
            LIB_STATUS_OK || fixture.fault.valid ||
        (after.data.dr6 & (1u | 0x00004000u)) != (1u | 0x00004000u) ||
        fixture.memory[0x1000u] != 0x5au) return 0;
    /* ENTER writes the final frame pointer after the debugger's 32-value window. */
    static const lib_u8 enter[] = {0xc8u, 0u, 0u, 31u};
    x86_core_soft_test_cpu_support_instruction_prepare(&fixture, profile);
    fixture.cpu.data.sp = 0x8000u;
    fixture.cpu.data.bp = 0x9000u;
    fixture.cpu.data.dr0 = 0x7fc0u;
    fixture.cpu.data.dr7 = 0x00010001u;
    if (x86_core_soft_test_cpu_support_instruction_run(&fixture, enter, sizeof(enter), &after) !=
            LIB_STATUS_OK || fixture.fault.valid || !fixture.delivered_exception.valid ||
        fixture.delivered_exception.exception_mask != X86_CORE_BASE_VCPUINS_EXCEPT_DB ||
        fixture.delivered_exception.point.eip != sizeof(enter) ||
        (after.data.dr6 & 1u) == 0u) return 0;
    return 1;
}

static lib_bool x86_core_soft_test_cpu_debug_state_test_popf_completion(void)
{
    static const lib_u8 forms[][2] = {{0x9du,0u}, {0x66u,0x9du}};
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_8088,
        X86_CORE_BASE_CPU_PROFILE_80186, X86_CORE_BASE_CPU_PROFILE_80286,
        X86_CORE_BASE_CPU_PROFILE_80386, X86_CORE_BASE_CPU_PROFILE_80486SX
    };
    lib_size profile;
    lib_u8 form, old_rf, popped_rf, old_tf, popped_tf;
    lib_u32 rf_failures = 0u, tf_failures = 0u;

    for (x86_core_base_cpu_profile rf_profile = X86_CORE_BASE_CPU_PROFILE_80386;
         rf_profile <= X86_CORE_BASE_CPU_PROFILE_80486SX; ++rf_profile)
    for (form = 0u; form < 2u; ++form)
    for (old_rf = 0u; old_rf < 2u; ++old_rf)
    for (popped_rf = 0u; popped_rf < 2u; ++popped_rf) {
        x86_core_soft_test_cpu_support_instruction_fixture fixture;
        x86_core_soft_cpu_registers after;
        const lib_u32 image = 0x02u | (popped_rf ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF : 0u);

        x86_core_soft_test_cpu_support_instruction_prepare(&fixture, rf_profile);
        fixture.cpu.data.sp = 0x8000u;
        fixture.cpu.data.eflags = 0x02u | (old_rf ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF : 0u);
        lib_memory_copy(fixture.memory + 0x8000u, &image, form ? 4u : 2u);
        if (x86_core_soft_test_cpu_support_instruction_run(&fixture, forms[form], form + 1u, &after) !=
                LIB_STATUS_OK || fixture.fault.valid ||
            (after.data.eflags & X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF) !=
                (old_rf ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF : 0u) ||
            after.data.eip != form + 1u || after.data.sp != 0x8000u +
                (form ? 4u : 2u)) ++rf_failures;
    }
    for (profile = 0u; profile < sizeof(profiles) / sizeof(profiles[0]); ++profile)
    for (form = 0u; form < (profiles[profile] >= X86_CORE_BASE_CPU_PROFILE_80386 ?
        2u : 1u); ++form)
    for (old_tf = 0u; old_tf < 2u; ++old_tf)
    for (popped_tf = 0u; popped_tf < 2u; ++popped_tf) {
        x86_core_soft_test_cpu_support_instruction_fixture fixture;
        x86_core_soft_cpu_registers after;
        const lib_u16 handler[] = {0x0100u,0u};
        const lib_u32 image = 0x02u | (popped_tf ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_TF : 0u);
        lib_u16 return_ip = 0u;

        x86_core_soft_test_cpu_support_instruction_prepare(&fixture, profiles[profile]);
        fixture.cpu.data.sp = 0x8000u;
        fixture.cpu.data.eflags = 0x02u | (old_tf ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_TF : 0u);
        lib_memory_copy(fixture.memory + 4u, handler, sizeof(handler));
        fixture.memory[0x0100u] = 0x90u;
        lib_memory_copy(fixture.memory + 0x8000u, &image, form ? 4u : 2u);
        if (x86_core_soft_test_cpu_support_instruction_run(&fixture, forms[form], form + 1u, &after) !=
                LIB_STATUS_OK || fixture.fault.valid) {
            ++tf_failures;
            continue;
        }
        lib_memory_copy(&return_ip, fixture.memory + after.data.sp,
            sizeof(return_ip));
        if (old_tf ? (!fixture.delivered_exception.valid ||
                fixture.delivered_exception.exception_mask != X86_CORE_BASE_VCPUINS_EXCEPT_DB ||
                after.data.eip != 0x0100u || return_ip != form + 1u ||
                (profiles[profile] >= X86_CORE_BASE_CPU_PROFILE_80386 &&
                    (after.data.dr6 & 0x00004000u) == 0u)) :
            (fixture.delivered_exception.valid || after.data.eip != form + 1u ||
                (after.data.eflags & X86_CORE_SOFT_CPU_VCPU_EFLAGS_TF) !=
                    (popped_tf ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_TF : 0u))) ++tf_failures;
    }
    lib_c_printf("POPF completion RF cases=16 failures=%u; TF cases=32 failures=%u\n",
        (unsigned)rf_failures, (unsigned)tf_failures);
    return rf_failures == 0u && tf_failures == 0u;
}

static lib_bool x86_core_soft_test_cpu_debug_state_test_rf_images(x86_core_base_cpu_profile profile)
{
    static const struct {
        lib_u8 code[2];
        lib_u8 length;
        lib_u8 vector;
        lib_bool fault;
    } cases[] = {
        {{0xf6u,0xf1u},2u,0u,LIB_TRUE},
        {{0x0fu,0x0bu},2u,6u,LIB_TRUE},
        {{0x90u,0u},1u,1u,LIB_TRUE},
        {{0x90u,0u},1u,1u,LIB_FALSE},
        {{0xcdu,0x20u},2u,0x20u,LIB_FALSE}
    };
    static const lib_u8 gdt[] = {
        0,0,0,0,0,0,0,0,
        0xffu,0xffu,0,0,0,0x9au,0,0
    };
    lib_u8 mode, wide, old_rf;
    lib_size index;
    lib_u32 failures = 0u;

    for (mode = 0u; mode < 2u; ++mode)
    for (wide = 0u; wide <= mode; ++wide)
    for (old_rf = 0u; old_rf < 2u; ++old_rf)
    for (index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index) {
        x86_core_soft_test_cpu_support_instruction_fixture fixture;
        x86_core_soft_cpu_registers after;
        const lib_u8 vector = cases[index].vector;
        const lib_u16 real_gate[] = {0x0100u,0u};
        const lib_u8 gate[] = {0u,1u,8u,0u,0u,
            (lib_u8)(wide ? 0x8eu : 0x86u),0u,0u};
        lib_u32 image = 0u;
        lib_u32 flags = 0x02u | (old_rf ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF : 0u);

        /* An execution breakpoint is suppressed by RF. Test that fault with
         * RF clear; the other faults cover both incoming RF states. */
        if (index == 2u && old_rf) continue;
        x86_core_soft_test_cpu_support_instruction_prepare(&fixture, profile);
        fixture.cpu.data.sp = 0x8000u;
        if (index == 2u) fixture.cpu.data.dr7 = 1u;
        if (index == 3u) flags |= X86_CORE_SOFT_CPU_VCPU_EFLAGS_TF;
        if (mode) {
            x86_core_soft_test_cpu_support_instruction_enter_protected(&fixture, 0u, LIB_FALSE);
            fixture.cpu.data.gdtr.base = 0x300u;
            fixture.cpu.data.gdtr.limit = sizeof(gdt) - 1u;
            fixture.cpu.data.idtr.base = 0x400u;
            fixture.cpu.data.idtr.limit = 0x107u;
            lib_memory_copy(fixture.memory + 0x300u, gdt, sizeof(gdt));
            lib_memory_copy(fixture.memory + 0x400u + vector * 8u,
                gate, sizeof(gate));
        } else {
            lib_memory_copy(fixture.memory + vector * 4u,
                real_gate, sizeof(real_gate));
        }
        fixture.cpu.data.eflags = flags;
        fixture.cpu.data.cs.base = 0x2000u;
        fixture.cpu.data.dr0 = 0x2000u;
        lib_memory_copy(fixture.memory + 0x2000u, cases[index].code,
            cases[index].length);
        x86_core_soft_cpu_execution_refresh(&fixture.execution);
        after = fixture.cpu;
        if (fixture.execution.stop_requested ||
            fixture.fault.valid || after.data.eip != 0x0100u ||
            after.data.sp != 0x8000u - (wide ? 12u : 6u)) {
            lib_c_printf("RF delivery mode=%u wide=%u old=%u case=%u ip=%x sp=%x fault=%u\n",
                mode, wide, old_rf, (unsigned)index, after.data.eip,
                after.data.sp, fixture.fault.valid);
            ++failures;
            continue;
        }
        lib_memory_copy(&image, fixture.memory + after.data.sp +
            (wide ? 8u : 4u), wide ? 4u : 2u);
        if ((wide && (image & X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF) !=
                (cases[index].fault || (index == 4u && old_rf) ?
                    X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF : 0u)) ||
            (after.data.eflags & X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF) != 0u ||
            (cases[index].fault && (!fixture.delivered_exception.valid ||
                fixture.delivered_exception.eflags != flags))) {
            lib_c_printf("RF image mode=%u wide=%u old=%u case=%u image=%x live=%x diagnostic=%u/%x expected=%x\n",
                mode, wide, old_rf, (unsigned)index, image, after.data.eflags,
                fixture.delivered_exception.valid,
                fixture.delivered_exception.eflags, flags);
            ++failures;
        }
    }
    /* Failed delivery must retain the original state, not the RF fault image. */
    for (index = 0u; index < 2u; ++index)
    for (old_rf = 0u; old_rf < 2u; ++old_rf) {
        x86_core_soft_test_cpu_support_instruction_fixture fixture;
        x86_core_soft_cpu_registers after;
        const lib_u8 code[] = {0x0fu,0x0bu};
        const lib_u32 flags = 0x02u | (old_rf ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF : 0u);

        x86_core_soft_test_cpu_support_instruction_prepare(&fixture, profile);
        if (index == 1u && old_rf) continue;
        if (index == 1u) fixture.cpu.data.dr7 = 1u;
        fixture.cpu.data.eflags = flags;
        fixture.cpu.data.idtr.limit = 0u;
        if (x86_core_soft_test_cpu_support_instruction_run(&fixture, code, sizeof(code), &after) !=
                LIB_STATUS_OK || !x86_core_soft_cpu_is_shutdown(&fixture.execution) ||
            fixture.fault.valid || !fixture.delivered_exception.valid ||
            fixture.delivered_exception.exception_mask != X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN ||
            after.data.eflags != flags || fixture.delivered_exception.eflags != flags)
            ++failures;
    }
    lib_c_printf("RF fault/trap/image/rollback failures=%u\n",
        (unsigned)failures);
    return failures == 0u;
}

static lib_bool x86_core_soft_test_cpu_debug_state_test_ordinary_transfer_rf(x86_core_base_cpu_profile profile)
{
    static const struct {
        lib_u8 code[5];
        lib_u8 length;
        lib_u16 ip;
        lib_u16 sp;
    } cases[] = {
        {{0x90u,0u,0u,0u,0u},1u,1u,0x8000u},
        {{0xe8u,0u,0u,0u,0u},3u,3u,0x7ffeu},
        {{0xe9u,0u,0u,0u,0u},3u,3u,0x8000u},
        {{0x9au,0u,1u,0u,0u},5u,0x0100u,0x7ffcu},
        {{0xeau,0u,1u,0u,0u},5u,0x0100u,0x8000u}
    };
    lib_size index;
    lib_u8 old_rf;

    for (index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index)
    for (old_rf = 0u; old_rf < 2u; ++old_rf) {
        x86_core_soft_test_cpu_support_instruction_fixture fixture;
        x86_core_soft_cpu_registers after;

        x86_core_soft_test_cpu_support_instruction_prepare(&fixture, profile);
        fixture.cpu.data.sp = 0x8000u;
        fixture.cpu.data.eflags = 2u | (old_rf ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF : 0u);
        if (x86_core_soft_test_cpu_support_instruction_run(&fixture, cases[index].code,
                cases[index].length, &after) != LIB_STATUS_OK || fixture.fault.valid ||
            after.data.eip != cases[index].ip || after.data.sp != cases[index].sp ||
            (after.data.eflags & X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF) != 0u)
            return LIB_FALSE;
    }
    return LIB_TRUE;
}

static lib_bool x86_core_soft_test_cpu_debug_state_test_iret_completion(x86_core_base_cpu_profile profile)
{
    lib_u8 wide, bits;

    for (wide = 0u; wide < 2u; ++wide)
    for (bits = 0u; bits < 16u; ++bits) {
        x86_core_soft_test_cpu_support_instruction_fixture fixture;
        x86_core_soft_cpu_registers after;
        const lib_u8 code[] = {0x66u,0xcfu};
        const lib_u16 handler[] = {0x0200u,0u};
        const lib_u32 image = 2u | ((bits & 2u) ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_TF : 0u) |
            ((bits & 8u) ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF : 0u);
        const lib_u32 frame32[] = {0x0100u,0u,image};
        const lib_u16 frame16[] = {0x0100u,0u,(lib_u16)image};
        const lib_u32 expected_rf = (wide ? bits & 8u : bits & 4u) ?
            X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF : 0u;

        x86_core_soft_test_cpu_support_instruction_prepare(&fixture, profile);
        fixture.cpu.data.sp = 0x8000u;
        fixture.cpu.data.eflags = 2u | ((bits & 1u) ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_TF : 0u) |
            ((bits & 4u) ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF : 0u);
        lib_memory_copy(fixture.memory + 4u, handler, sizeof(handler));
        lib_memory_copy(fixture.memory + 0x8000u,
            wide ? (const void *)frame32 : (const void *)frame16,
            wide ? sizeof(frame32) : sizeof(frame16));
        if (x86_core_soft_test_cpu_support_instruction_run(&fixture, wide ? code : code + 1u,
                wide ? 2u : 1u, &after) != LIB_STATUS_OK || fixture.fault.valid)
            return LIB_FALSE;
        if (bits & 1u) {
            if (!fixture.delivered_exception.valid ||
                fixture.delivered_exception.exception_mask != X86_CORE_BASE_VCPUINS_EXCEPT_DB ||
                fixture.delivered_exception.point.eip != 0x0100u ||
                after.data.eip != 0x0200u ||
                (after.data.eflags & (X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_TF)) != 0u)
                return LIB_FALSE;
        } else if (fixture.delivered_exception.valid || after.data.eip != 0x0100u ||
            (after.data.eflags & X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF) != expected_rf ||
            (after.data.eflags & X86_CORE_SOFT_CPU_VCPU_EFLAGS_TF) != (image & X86_CORE_SOFT_CPU_VCPU_EFLAGS_TF))
            return LIB_FALSE;
    }
    return LIB_TRUE;
}

static lib_bool x86_core_soft_test_cpu_debug_state_test_ss_shadow(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386,
        X86_CORE_BASE_CPU_PROFILE_80486SX
    };
    static const struct {
        lib_u8 code[5];
        lib_u8 length;
    } cases[] = {
        {{0x8eu,0xd0u,0u,0u,0u},2u},
        {{0x17u,0u,0u,0u,0u},1u},
        {{0x0fu,0xb2u,0x06u,0u,0x10u},5u}
    };
    lib_size profile, index;
    lib_u32 failures = 0u;

    for (profile = 0u; profile < sizeof(profiles) / sizeof(profiles[0]); ++profile)
    for (index = 0u; index < (profile ? 3u : 2u); ++index) {
        x86_core_soft_test_cpu_support_instruction_fixture state;
        x86_core_soft_cpu_registers after;
        const lib_u16 vector[] = {0x0100u,0u};
        const lib_u16 pointer[] = {0x1234u,0u};
        const lib_u16 selector = 0u;

        x86_core_soft_test_cpu_support_instruction_prepare(&state, profiles[profile]);
        x86_core_soft_cpu_execution_load_segment(&state.execution,
            &state.cpu.data.cs, 0x0200u);
        state.cpu.data.sp = 0x8000u;
        state.cpu.data.eflags = 2u | X86_CORE_SOFT_CPU_VCPU_EFLAGS_TF;
        lib_memory_copy(state.memory + 4u, vector, sizeof(vector));
        lib_memory_copy(state.memory + 0x8000u, &selector, sizeof(selector));
        lib_memory_copy(state.memory + 0x1000u, pointer, sizeof(pointer));
        lib_memory_copy(state.memory + 0x2000u, cases[index].code,
            cases[index].length);
        x86_core_soft_cpu_execution_refresh(&state.execution);
        after = state.cpu;
        if (state.execution.stop_requested || state.fault.valid)
            return LIB_FALSE;
        if (index == 2u) {
            if (!state.delivered_exception.valid || after.data.eip != 0x0100u ||
                state.delivered_exception.point.eip != cases[index].length)
                ++failures;
        } else {
            if (state.delivered_exception.valid || after.data.eip != cases[index].length) {
                lib_c_printf("SS shadow profile=%u case=%u ip=%x trap=%u\n",
                    (unsigned)profiles[profile], (unsigned)index,
                    after.data.eip, state.delivered_exception.valid);
                ++failures;
                continue;
            }
            state.memory[0x2000u + cases[index].length] = 0x90u;
            x86_core_soft_cpu_execution_invalidate_prefetch(&state.execution);
            x86_core_soft_cpu_execution_refresh(&state.execution);
            if (!state.delivered_exception.valid || state.cpu.data.eip != 0x0100u ||
                state.delivered_exception.point.eip != cases[index].length + 1u)
                ++failures;
        }
    }
    lib_c_printf("SS/LSS single-step cases=8 failures=%u\n", (unsigned)failures);
    return failures == 0u;
}

static lib_bool x86_core_soft_test_cpu_debug_state_test_comparator_status(x86_core_base_cpu_profile profile)
{
    static const lib_u8 forms[][5] = {
        {0x90u,0u,0u,0u,0u}, {0xc6u,0x06u,0u,0x10u,0x5au}
    };
    lib_u8 form, enabled, matched, index, global;
    lib_u32 failures = 0u;

    for (form = 0u; form < 2u; ++form)
    for (global = 0u; global < 2u; ++global)
    for (enabled = 0u; enabled < 16u; ++enabled)
    for (matched = 0u; matched < 16u; ++matched) {
        x86_core_soft_test_cpu_support_instruction_fixture fixture;
        const lib_u16 vector[] = {0x0100u,0u};
        const lib_bool triggered = (enabled & matched) != 0u;
        const lib_u32 address = form ? 0x1000u : 0x2000u;

        x86_core_soft_test_cpu_support_instruction_prepare(&fixture, profile);
        x86_core_soft_cpu_execution_load_segment(&fixture.execution,
            &fixture.cpu.data.cs, 0x0200u);
        fixture.cpu.data.sp = 0x8000u;
        fixture.cpu.data.eflags = 2u;
        fixture.cpu.data.dr6 = 0x00004000u;
        for (index = 0u; index < 4u; ++index) {
            *x86_core_soft_test_cpu_debug_state_dr(&fixture.cpu, index) = (matched & (1u << index)) ?
                address : address + 0x100u;
            if (enabled & (1u << index))
                fixture.cpu.data.dr7 |= 1u << (2u * index + global);
            if (form) fixture.cpu.data.dr7 |= 1u << (16u + 4u * index);
        }
        lib_memory_copy(fixture.memory + 4u, vector, sizeof(vector));
        lib_memory_copy(fixture.memory + 0x2000u, forms[form], form ? 5u : 1u);
        x86_core_soft_cpu_execution_refresh(&fixture.execution);
        if (fixture.execution.stop_requested || fixture.fault.valid ||
            fixture.delivered_exception.valid != triggered ||
            fixture.cpu.data.dr6 != (0x00004000u | (triggered ? matched : 0u)) ||
            fixture.cpu.data.eip != (triggered ? 0x0100u : (form ? 5u : 1u)))
            ++failures;
    }
    lib_c_printf("Comparator cause/status cases=1024 failures=%u\n", (unsigned)failures);
    return failures == 0u;
}

static lib_bool x86_core_soft_test_cpu_debug_state_test_shadow_fault_boundary(x86_core_base_cpu_profile profile)
{
    static const lib_u8 forms[][2] = {{0x8eu,0xd0u},{0x17u,0u}};
    const lib_u16 handler[] = {0x0100u,0u};
    const lib_u8 write[] = {0xc6u,0x06u,0u,8u,0x5au};
    const lib_u32 initial_dr6 = profile == X86_CORE_BASE_CPU_PROFILE_80486SX ?
        0xffff0ff0u : 0u;
    lib_u8 form, mode;

    for (form = 0u; form < 2u; ++form)
    for (mode = 0u; mode < 3u; ++mode) {
        x86_core_soft_test_cpu_support_instruction_fixture state;
        const lib_u8 length = form ? 1u : 2u;

        x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);
        x86_core_soft_cpu_execution_load_segment(&state.execution,
            &state.cpu.data.cs, 0x0200u);
        state.cpu.data.sp = 0x8000u;
        state.cpu.data.eflags = 2u;
        lib_memory_copy(state.memory + 4u, handler, sizeof(handler));
        lib_memory_copy(state.memory + 0x2000u, forms[form], length);
        if (mode == 0u) {
            state.memory[0x2000u + length] = 0x90u;
            state.memory[0x2001u + length] = 0x90u;
            state.cpu.data.dr0 = 0x2000u + length;
            state.cpu.data.dr7 = 1u;
        } else {
            lib_memory_copy(state.memory + 0x2000u + length,
                mode == 2u ? forms[form] : write, mode == 2u ? length : sizeof(write));
            if (mode == 2u) lib_memory_copy(state.memory + 0x2000u + 2u * length,
                write, sizeof(write));
            state.cpu.data.dr0 = 0x0800u;
            state.cpu.data.dr7 = 0x00010001u;
        }
        x86_core_soft_cpu_execution_refresh(&state.execution);
        if (state.execution.stop_requested || state.delivered_exception.valid ||
            state.cpu.data.eip != length) return LIB_FALSE;
        x86_core_soft_cpu_execution_refresh(&state.execution);
        if (mode == 0u) {
            if (state.execution.stop_requested || state.delivered_exception.valid ||
                state.cpu.data.eip != length + 1u || state.cpu.data.dr6 != initial_dr6)
                return LIB_FALSE;
            state.cpu.data.dr0 = 0x2001u + length;
            x86_core_soft_cpu_execution_refresh(&state.execution);
            if (!state.delivered_exception.valid || state.cpu.data.eip != 0x0100u ||
                state.delivered_exception.point.eip != length + 1u)
                return LIB_FALSE;
        } else {
            if (mode == 2u) {
                if (state.execution.stop_requested || state.delivered_exception.valid ||
                    state.cpu.data.eip != 2u * length) return LIB_FALSE;
                x86_core_soft_cpu_execution_refresh(&state.execution);
            }
            if (state.execution.stop_requested || !state.delivered_exception.valid ||
                state.cpu.data.eip != 0x0100u || state.cpu.data.dr6 != (initial_dr6 | 1u) ||
                state.memory[0x0800u] != 0x5au ||
                state.delivered_exception.point.eip != length * (mode == 2u ? 2u : 1u) +
                    sizeof(write)) return LIB_FALSE;
        }
    }
    return LIB_TRUE;
}

static lib_bool x86_core_soft_test_cpu_debug_state_test_sx_dr_aliases(void)
{
    for (lib_u8 alias = 4u; alias < 6u; ++alias)
    for (lib_u8 write = 0u; write < 2u; ++write)
    for (lib_u8 reg = 0u; reg < 8u; ++reg)
    for (lib_u8 code32 = 0u; code32 < 2u; ++code32)
    for (lib_u8 prefixes = 0u; prefixes < 4u; ++prefixes)
    for (lib_u8 protected_mode = 0u; protected_mode < 2u; ++protected_mode) {
        x86_core_soft_test_cpu_support_instruction_fixture fixture;
        x86_core_soft_cpu_registers before, after;
        x86_core_soft_cpu_instruction before_instructions;
        x86_core_base_machine_cpu_execution_context before_context;
        x86_core_soft_cpu_instruction_lexeme scanned, previewed;
        lib_u8 code[5], bytes = 0u;
        const lib_u32 value = alias == 4u ? 0xffff0ff1u : 0x1400u;

        x86_core_soft_test_cpu_support_instruction_prepare(&fixture, X86_CORE_BASE_CPU_PROFILE_80486SX);
        if (protected_mode) x86_core_soft_test_cpu_support_instruction_prepare_protected_exception(&fixture, 0u);
        lib_u32 *const gprs[] = {
            &fixture.cpu.data.eax, &fixture.cpu.data.ecx,
            &fixture.cpu.data.edx, &fixture.cpu.data.ebx,
            &fixture.cpu.data.esp, &fixture.cpu.data.ebp,
            &fixture.cpu.data.esi, &fixture.cpu.data.edi
        };
        fixture.cpu.data.cs.seg.exec.defsize = code32;
        *x86_core_soft_test_cpu_debug_state_dr(&fixture.cpu, (lib_u8)(alias + 2u)) = write ?
            (alias == 4u ? 0xffff0ff0u : 0x400u) : value;
        *gprs[reg] = write ? value : 0x12345678u;
        if (prefixes & 1u) code[bytes++] = 0x66u;
        if (prefixes & 2u) code[bytes++] = 0x67u;
        code[bytes++] = 0x0fu;
        code[bytes++] = write ? 0x23u : 0x21u;
        code[bytes++] = (lib_u8)(0xc0u | (alias << 3u) | reg);
        lib_memory_copy(fixture.memory, code, bytes);
        before = fixture.cpu;
        before_instructions = fixture.instructions;
        before_context = fixture.execution;
        const lib_u32 writes_before = fixture.writes;
        const lib_bool scan_ok = x86_core_soft_cpu_instruction_lexeme_scan(code,
            bytes, X86_CORE_BASE_CPU_PROFILE_80486SX, code32, &scanned);
        const lib_bool preview_ok = x86_core_soft_cpu_execution_preview_lexeme(
            &fixture.execution, &previewed);
        const x86_core_soft_cpu_instruction_metadata metadata =
            x86_core_soft_cpu_instruction_metadata_get(X86_CORE_SOFT_CPU_INSTRUCTION_0F,
                write ? 0x23u : 0x21u, code[bytes - 1u]);
        lib_u8 memory_code[7] = {0u};
        x86_core_soft_cpu_instruction_lexeme rejected;

        lib_memory_copy(memory_code, code, bytes);
        memory_code[bytes - 1u] &= 0x3fu;

        if (!scan_ok || !preview_ok || !scanned.available || !previewed.available ||
            scanned.byte_count != bytes || previewed.byte_count != bytes ||
            scanned.component_count != previewed.component_count ||
            !metadata.valid || metadata.minimum_cpu != X86_CORE_BASE_CPU_PROFILE_80486SX ||
            x86_core_soft_cpu_instruction_lexeme_scan(code, bytes,
                X86_CORE_BASE_CPU_PROFILE_80386, code32, &rejected) || rejected.available ||
            x86_core_soft_cpu_instruction_lexeme_scan(memory_code, sizeof(memory_code),
                X86_CORE_BASE_CPU_PROFILE_80486SX, code32, &rejected) || rejected.available ||
            lib_memory_compare(&before, &fixture.cpu, sizeof(before)) ||
            lib_memory_compare(&before_instructions, &fixture.instructions,
                sizeof(before_instructions)) ||
            lib_memory_compare(&before_context, &fixture.execution,
                sizeof(before_context)) || fixture.writes != writes_before) {
            lib_c_fprintf(lib_c_stderr,
                "DR alias preview alias=%u write=%u reg=%u code32=%u prefixes=%u protected=%u scan=%u preview=%u bytes=%u\n",
                alias, write, reg, code32, prefixes, protected_mode, scan_ok,
                preview_ok, bytes);
            return LIB_FALSE;
        }
        if (x86_core_soft_test_cpu_support_instruction_run(&fixture, code, bytes, &after) != LIB_STATUS_OK ||
            fixture.fault.valid || fixture.delivered_exception.valid ||
            after.data.eip != bytes || *gprs[reg] != value || after.data.eflags != 2u ||
            *x86_core_soft_test_cpu_debug_state_dr(&after, (lib_u8)(alias + 2u)) != value)
            return LIB_FALSE;
    }
    return LIB_TRUE;
}

static lib_bool x86_core_soft_test_cpu_debug_state_test_general_detect(void)
{
    const lib_u8 indices[] = {0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u};

    for (lib_size index = 0u; index < sizeof(indices) / sizeof(indices[0]); ++index)
    for (lib_u8 reg = 0u; reg < 8u; ++reg)
    for (lib_u8 write = 0u; write < 2u; ++write)
    for (lib_u8 code32 = 0u; code32 < 2u; ++code32)
    for (lib_u8 prefixes = 0u; prefixes < 4u; ++prefixes)
    for (lib_u8 protected_mode = 0u; protected_mode < 2u; ++protected_mode)
    for (lib_u8 resume_flag = 0u; resume_flag < 2u; ++resume_flag) {
        x86_core_soft_test_cpu_support_instruction_fixture fixture;
        x86_core_soft_cpu_registers before, after;
        const lib_u16 handler[] = {0x100u, 0u};
        lib_u8 code[5], bytes = 0u;
        lib_u32 frame[3];
        lib_u16 real_frame[3];

        x86_core_soft_test_cpu_support_instruction_prepare(&fixture, X86_CORE_BASE_CPU_PROFILE_80486SX);
        if (protected_mode) {
            x86_core_soft_test_cpu_support_instruction_prepare_protected_exception(&fixture, 0u);
            lib_memory_copy(fixture.memory + 0x408u, fixture.memory + 0x468u, 8u);
        } else {
            lib_memory_copy(fixture.memory + 4u, handler, sizeof(handler));
            fixture.cpu.data.esp = 0x800u;
            fixture.cpu.data.cs.selector = 0x1000u;
        }
        fixture.cpu.data.cs.base = 0x10000u;
        fixture.cpu.data.cs.seg.exec.defsize = code32;
        fixture.cpu.data.eax = 0x12345678u;
        fixture.cpu.data.ecx = 0x23456789u;
        fixture.cpu.data.edx = 0x3456789au;
        fixture.cpu.data.ebx = 0x456789abu;
        fixture.cpu.data.ebp = 0x56789abcu;
        fixture.cpu.data.esi = 0x6789abcdu;
        fixture.cpu.data.edi = 0x789abcdeu;
        fixture.cpu.data.dr0 = 0x11111111u;
        fixture.cpu.data.dr1 = 0x22222222u;
        fixture.cpu.data.dr2 = 0x33333333u;
        fixture.cpu.data.dr3 = 0x44444444u;
        fixture.cpu.data.dr6 = 0xffff0ff1u;
        fixture.cpu.data.dr7 = 0x2400u;
        fixture.cpu.data.eflags |= X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF |
            (resume_flag ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF : 0u);
        before = fixture.cpu;
        if (prefixes & 1u) code[bytes++] = 0x66u;
        if (prefixes & 2u) code[bytes++] = 0x67u;
        code[bytes++] = 0x0fu;
        code[bytes++] = write ? 0x23u : 0x21u;
        code[bytes++] = (lib_u8)(0xc0u | (indices[index] << 3u) | reg);
        lib_memory_copy(fixture.memory + 0x10000u, code, bytes);
        x86_core_soft_cpu_execution_refresh(&fixture.execution);
        after = fixture.cpu;
        if (fixture.execution.stop_requested ||
            fixture.fault.valid || !fixture.delivered_exception.valid ||
            fixture.delivered_exception.exception_mask != X86_CORE_BASE_VCPUINS_EXCEPT_DB ||
            fixture.delivered_exception.exception_code != 0u ||
            fixture.delivered_exception.point.eip != 0u ||
            fixture.delivered_exception.eflags != before.data.eflags ||
            after.data.eax != before.data.eax ||
            after.data.ecx != before.data.ecx || after.data.edx != before.data.edx ||
            after.data.ebx != before.data.ebx || after.data.ebp != before.data.ebp ||
            after.data.esi != before.data.esi || after.data.edi != before.data.edi ||
            after.data.dr0 != before.data.dr0 || after.data.dr1 != before.data.dr1 ||
            after.data.dr2 != before.data.dr2 || after.data.dr3 != before.data.dr3 ||
            after.data.dr6 != (before.data.dr6 | 0x2000u) ||
            after.data.dr7 != (before.data.dr7 & ~0x2000u) ||
            after.data.eip != (protected_mode ? 0x300u : 0x100u) ||
            after.data.esp != 0x800u - (protected_mode ? 12u : 6u)) {
            lib_c_fprintf(lib_c_stderr,
                "GD: dr=%u reg=%u write=%u code32=%u prefix=%u protected=%u rf=%u dr6=%x dr7=%x\n",
                (lib_u32)indices[index], (lib_u32)reg, (lib_u32)write, (lib_u32)code32,
                (lib_u32)prefixes, (lib_u32)protected_mode, (lib_u32)resume_flag,
                after.data.dr6, after.data.dr7);
            return LIB_FALSE;
        }
        if (protected_mode) {
            lib_memory_copy(frame, fixture.memory + after.data.esp, sizeof(frame));
            if (frame[0] != 0u || frame[1] != before.data.cs.selector ||
                frame[2] != (before.data.eflags | X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF)) return LIB_FALSE;
        } else {
            lib_memory_copy(real_frame, fixture.memory + after.data.esp, sizeof(real_frame));
            if (real_frame[0] != 0u || real_frame[1] != before.data.cs.selector ||
                real_frame[2] != before.data.flags) return LIB_FALSE;
        }
    }
    return LIB_TRUE;
}

static lib_bool x86_core_soft_test_cpu_debug_state_test_general_detect_priority(void)
{
    for (lib_u8 mode = 0u; mode < 5u; ++mode)
    for (lib_u8 locked = 0u; locked < 2u; ++locked)
    for (lib_u8 write = 0u; write < 2u; ++write)
    for (lib_u8 reg = 0u; reg < 8u; ++reg)
    for (lib_u8 prefixes = 0u; prefixes < 4u; ++prefixes) {
        x86_core_soft_test_cpu_support_instruction_fixture fixture;
        x86_core_soft_cpu_registers before, after;
        lib_u8 code[6], bytes = 0u;
        const lib_u8 vector = locked ? 6u : 13u;
        const lib_bool vm86 = mode == 4u;
        const lib_u32 words = vm86 ? (locked ? 9u : 10u) : (locked ? 3u : 4u);
        lib_u32 frame[10];
        const lib_u8 error_words = locked ? 0u : 1u;

        if (mode == 0u && !locked) continue;
        x86_core_soft_test_cpu_support_instruction_prepare(&fixture, X86_CORE_BASE_CPU_PROFILE_80486SX);
        x86_core_soft_test_cpu_support_instruction_prepare_protected_exception(&fixture, mode);
        if (locked) lib_memory_copy(fixture.memory + 0x430u,
            fixture.memory + 0x468u, 8u);
        fixture.cpu.data.eax = 0x12345678u;
        fixture.cpu.data.dr6 = 0xffff0ff1u;
        fixture.cpu.data.dr7 = 0x2400u;
        before = fixture.cpu;
        if (locked) code[bytes++] = 0xf0u;
        if (prefixes & 1u) code[bytes++] = 0x66u;
        if (prefixes & 2u) code[bytes++] = 0x67u;
        code[bytes++] = 0x0fu;
        code[bytes++] = write ? 0x23u : 0x21u;
        code[bytes++] = (lib_u8)(0xc0u | reg);
        if (x86_core_soft_test_cpu_support_instruction_run(&fixture, code, bytes, &after) != LIB_STATUS_OK ||
            fixture.fault.valid || !fixture.delivered_exception.valid ||
            fixture.delivered_exception.exception_mask != (1u << vector) ||
            fixture.delivered_exception.exception_code != 0u ||
            fixture.delivered_exception.point.eip != 0u ||
            after.data.eax != before.data.eax || after.data.dr0 != before.data.dr0 ||
            after.data.ecx != before.data.ecx || after.data.edx != before.data.edx ||
            after.data.ebx != before.data.ebx || after.data.ebp != before.data.ebp ||
            after.data.esi != before.data.esi || after.data.edi != before.data.edi ||
            after.data.dr6 != before.data.dr6 || after.data.dr7 != before.data.dr7 ||
            after.data.eip != 0x300u ||
            after.data.esp != (vm86 ? 0x1000u : 0x800u) - words * 4u)
            return LIB_FALSE;
        lib_memory_copy(frame, fixture.memory + after.data.esp, words * 4u);
        if ((error_words && frame[0] != 0u) || frame[error_words] != 0u ||
            frame[error_words + 1u] != before.data.cs.selector ||
            frame[error_words + 2u] != (before.data.eflags | X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF))
            return LIB_FALSE;
    }
    return LIB_TRUE;
}

static lib_bool x86_core_soft_test_cpu_debug_state_test_trap_clears_general_detect(void)
{
    for (lib_u8 protected_mode = 0u; protected_mode < 2u; ++protected_mode)
    for (lib_u8 code32 = 0u; code32 < 2u; ++code32) {
        x86_core_soft_test_cpu_support_instruction_fixture fixture;
        x86_core_soft_cpu_registers after;
        const lib_u16 handler[] = {0x100u, 0u};
        const lib_u8 code[] = {0x90u};

        x86_core_soft_test_cpu_support_instruction_prepare(&fixture, X86_CORE_BASE_CPU_PROFILE_80486SX);
        if (protected_mode) {
            x86_core_soft_test_cpu_support_instruction_prepare_protected_exception(&fixture, 0u);
            lib_memory_copy(fixture.memory + 0x408u, fixture.memory + 0x468u, 8u);
        } else {
            lib_memory_copy(fixture.memory + 4u, handler, sizeof(handler));
            fixture.cpu.data.esp = 0x800u;
        }
        fixture.cpu.data.eflags |= X86_CORE_SOFT_CPU_VCPU_EFLAGS_TF;
        fixture.cpu.data.cs.seg.exec.defsize = code32;
        fixture.cpu.data.dr7 = 0x2400u;
        if (x86_core_soft_test_cpu_support_instruction_run(&fixture, code, sizeof(code), &after) != LIB_STATUS_OK ||
            fixture.fault.valid || !fixture.delivered_exception.valid ||
            fixture.delivered_exception.exception_mask != X86_CORE_BASE_VCPUINS_EXCEPT_DB ||
            fixture.delivered_exception.point.eip != 1u ||
            after.data.dr6 != 0xffff4ff0u || after.data.dr7 != 0x400u ||
            after.data.eip != (protected_mode ? 0x300u : 0x100u) ||
            after.data.esp != 0x800u - (protected_mode ? 12u : 6u)) {
            lib_c_printf("debug trap frame: protected=%u code32=%u sp=%x\n",
                (lib_u32)protected_mode, (lib_u32)code32, after.data.esp);
            return LIB_FALSE;
        }
    }
    return LIB_TRUE;
}

static lib_bool x86_core_soft_test_cpu_debug_state_test_int1(void)
{
    static const lib_u8 gates[] = {0x06u, 0x07u, 0x0eu, 0x0fu};

    for (lib_u8 mode = 0u; mode < 6u; ++mode)
    for (lib_u8 code32 = 0u; code32 < 2u; ++code32)
    for (lib_u8 prefixes = 0u; prefixes < 4u; ++prefixes)
    for (lib_size gate = 0u; gate < sizeof(gates); ++gate)
    for (lib_u8 dpl = 0u; dpl < (mode ? 4u : 1u); ++dpl)
    for (lib_u8 iopl = 0u; iopl < 4u; ++iopl)
    for (lib_u8 vme = 0u; vme < (mode == 5u ? 2u : 1u); ++vme)
    for (lib_u8 controls = 0u; controls < 16u; ++controls) {
        x86_core_soft_test_cpu_support_instruction_fixture fixture;
        x86_core_soft_cpu_instruction_lexeme lexeme;
        x86_core_soft_cpu_registers before, after;
        lib_u8 code[3], bytes = 0u;
        lib_u32 frame[3] = {0};
        const lib_bool wide = mode && (gates[gate] & 8u);
        const lib_u32 stack = mode == 5u ? 0x1000u - 36u :
            0x800u - (wide ? 12u : 6u);
        const lib_u32 handler = mode ? 0x300u : 0x100u;

        if ((mode == 0u && gate != 0u) || (mode == 5u && (code32 || gate < 2u))) continue;
        if (prefixes & 1u) code[bytes++] = 0x66u;
        if (prefixes & 2u) code[bytes++] = 0x67u;
        code[bytes++] = 0xf1u;
        if (!x86_core_soft_cpu_instruction_lexeme_scan(code, bytes,
                X86_CORE_BASE_CPU_PROFILE_80486SX, code32, &lexeme) ||
            !lexeme.available || lexeme.byte_count != bytes) {
            lib_c_printf("INT1 admission: mode=%u code32=%u prefix=%u\n",
                (lib_u32)mode, (lib_u32)code32, (lib_u32)prefixes);
            return LIB_FALSE;
        }
        x86_core_soft_test_cpu_support_instruction_prepare(&fixture, X86_CORE_BASE_CPU_PROFILE_80486SX);
        if (mode) {
            x86_core_soft_test_cpu_support_instruction_prepare_protected_exception(&fixture, mode == 5u ? 4u : mode - 1u);
            lib_memory_copy(fixture.memory + 0x408u, fixture.memory + 0x468u, 8u);
            fixture.memory[0x40du] = (lib_u8)(0x80u | (dpl << 5u) | gates[gate]);
            if (mode == 5u) {
                fixture.cpu.data.cs.selector = 0u;
                fixture.cpu.data.ss.selector = 0u;
            }
        } else {
            const lib_u16 vector[] = {0x100u, 0u};

            lib_memory_copy(fixture.memory + 4u, vector, sizeof(vector));
            fixture.cpu.data.esp = 0x800u;
        }
        fixture.cpu.data.cs.seg.exec.defsize = code32;
        fixture.cpu.data.cr4 = vme ? X86_CORE_SOFT_CPU_VCPU_CR4_VME : 0u;
        fixture.cpu.data.eax = 0x11223344u;
        fixture.cpu.data.ecx = 0x55667788u;
        fixture.cpu.data.dr6 = (controls & 4u) ? 0xffffefffu : 0xffff0ff0u;
        fixture.cpu.data.dr7 = 0x400u | ((controls & 2u) ? 0x2000u : 0u);
        fixture.cpu.data.eflags |= X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_DF | ((lib_u32)iopl << 12u) |
            ((controls & 1u) ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_TF : 0u) |
            ((controls & 4u) ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF : 0u) |
            ((controls & 8u) ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF : 0u);
        before = fixture.cpu;
        if (x86_core_soft_test_cpu_support_instruction_run(&fixture, code, bytes, &after) != LIB_STATUS_OK ||
            fixture.fault.valid || !fixture.delivered_exception.valid ||
            fixture.delivered_exception.exception_mask != X86_CORE_BASE_VCPUINS_EXCEPT_DB ||
            fixture.delivered_exception.exception_code != 0u ||
            fixture.delivered_exception.point.eip != bytes ||
            fixture.delivered_exception.point.cs != before.data.cs.selector ||
            fixture.delivered_exception.eflags != (before.data.eflags & ~X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF) ||
            after.data.eip != handler || after.data.esp != stack ||
            after.data.dr6 != before.data.dr6 || after.data.dr7 != 0x400u ||
            after.data.eax != before.data.eax || after.data.ecx != before.data.ecx ||
            (after.data.eflags & (X86_CORE_SOFT_CPU_VCPU_EFLAGS_TF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_VM)) != 0u ||
            (after.data.eflags & X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF) !=
                ((mode && (gates[gate] & 1u)) ? before.data.eflags & X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF : 0u) ||
            fixture.execution.debug_trap_pending || fixture.execution.debug_trap_cause != 0u) {
            lib_c_printf("INT1 result: mode=%u code32=%u prefix=%u gate=%x dpl=%u iopl=%u vme=%u controls=%u ip=%x sp=%x dr6=%x event=%x/%x\n",
                (lib_u32)mode, (lib_u32)code32, (lib_u32)prefixes, (lib_u32)gates[gate],
                (lib_u32)dpl, (lib_u32)iopl, (lib_u32)vme, (lib_u32)controls,
                after.data.eip, after.data.esp, after.data.dr6,
                fixture.delivered_exception.exception_mask, fixture.delivered_exception.exception_code);
            return LIB_FALSE;
        }
        for (lib_u8 slot = 0u; slot < 3u; ++slot)
            lib_memory_copy(&frame[slot], fixture.memory + stack + slot * (wide ? 4u : 2u),
                wide ? 4u : 2u);
        if (frame[0] != bytes || frame[1] != before.data.cs.selector ||
            frame[2] != ((before.data.eflags & ~X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF) & (wide ? LIB_UINT32_MAX : 0xffffu)))
            return LIB_FALSE;
    }
    for (x86_core_base_cpu_profile profile = X86_CORE_BASE_CPU_PROFILE_8086;
         profile <= X86_CORE_BASE_CPU_PROFILE_80486SX; ++profile) {
        x86_core_soft_test_cpu_support_instruction_fixture fixture;
        x86_core_soft_cpu_instruction_lexeme lexeme;
        const lib_u8 code[] = {0xf0u, 0xf1u};
        const lib_u8 start = profile == X86_CORE_BASE_CPU_PROFILE_80486SX ? 0u : 1u;

        x86_core_soft_test_cpu_support_instruction_prepare(&fixture, profile);
        if (x86_core_soft_cpu_instruction_lexeme_scan(code + start, sizeof(code) - start,
                profile, LIB_FALSE, &lexeme) || lexeme.available ||
            !x86_core_soft_test_cpu_support_instruction_expect_real_fault(&fixture, code + start, sizeof(code) - start, 6u))
            return LIB_FALSE;
    }
    return LIB_TRUE;
}

static lib_bool x86_core_soft_test_cpu_debug_state_test_int1_entry_failures(void)
{
    for (lib_u8 mode = 0u; mode < 5u; ++mode)
    for (lib_u8 code32 = 0u; code32 < 2u; ++code32)
    for (lib_u8 prefixes = 0u; prefixes < 4u; ++prefixes)
    for (lib_u8 failure = 0u; failure < 3u; ++failure)
    for (lib_u8 controls = 0u; controls < 8u; ++controls) {
        x86_core_soft_test_cpu_support_instruction_fixture fixture;
        x86_core_soft_cpu_registers before, after;
        lib_u8 code[3], bytes = 0u;
        lib_u32 frame[4];
        const lib_u32 error = failure == 2u ? 1u : 0x0bu;
        const lib_u32 vector = failure == 1u ? X86_CORE_BASE_VCPUINS_EXCEPT_NP : X86_CORE_BASE_VCPUINS_EXCEPT_GP;
        const lib_u32 stack = mode == 4u ? 0x1000u - 40u : 0x800u - 16u;

        if (mode == 4u && code32) continue;
        if (prefixes & 1u) code[bytes++] = 0x66u;
        if (prefixes & 2u) code[bytes++] = 0x67u;
        code[bytes++] = 0xf1u;
        x86_core_soft_test_cpu_support_instruction_prepare(&fixture, X86_CORE_BASE_CPU_PROFILE_80486SX);
        x86_core_soft_test_cpu_support_instruction_prepare_protected_exception(&fixture, mode);
        lib_memory_copy(fixture.memory + 0x408u, fixture.memory + 0x468u, 8u);
        lib_memory_copy(fixture.memory + 0x458u, fixture.memory + 0x468u, 8u);
        if (failure < 2u) fixture.memory[0x40du] = failure ? 0x0eu : 0x80u;
        else fixture.memory[0x40au] = 0u;
        if (mode == 4u) {
            fixture.cpu.data.cs.selector = 0u;
            fixture.cpu.data.ss.selector = 0u;
        }
        fixture.cpu.data.cs.seg.exec.defsize = code32;
        fixture.cpu.data.dr7 = 0x400u | ((controls & 2u) ? 0x2000u : 0u);
        fixture.cpu.data.eflags |= ((controls & 1u) ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_TF : 0u) |
            ((controls & 4u) ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF : 0u);
        before = fixture.cpu;
        if (x86_core_soft_test_cpu_support_instruction_run(&fixture, code, bytes, &after) != LIB_STATUS_OK ||
            fixture.fault.valid || !fixture.delivered_exception.valid ||
            fixture.delivered_exception.exception_mask != vector ||
            fixture.delivered_exception.exception_code != error ||
            fixture.delivered_exception.point.eip != bytes ||
            fixture.delivered_exception.eflags != (before.data.eflags & ~X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF) ||
            after.data.eip != 0x300u || after.data.esp != stack ||
            after.data.dr6 != before.data.dr6 || after.data.dr7 != before.data.dr7 ||
            fixture.execution.debug_trap_pending || fixture.execution.debug_trap_cause != 0u) {
            lib_c_printf("INT1 entry failure: mode=%u code32=%u prefix=%u failure=%u controls=%u event=%x/%x point=%x sp=%x dr7=%x\n",
                (lib_u32)mode, (lib_u32)code32, (lib_u32)prefixes, (lib_u32)failure,
                (lib_u32)controls, fixture.delivered_exception.exception_mask,
                fixture.delivered_exception.exception_code, fixture.delivered_exception.point.eip,
                after.data.esp, after.data.dr7);
            return LIB_FALSE;
        }
        lib_memory_copy(frame, fixture.memory + stack, sizeof(frame));
        if (frame[0] != error || frame[1] != bytes || frame[2] != before.data.cs.selector ||
            frame[3] != (before.data.eflags | X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF))
            return LIB_FALSE;
    }
    return LIB_TRUE;
}

static lib_bool x86_core_soft_test_cpu_debug_state_test_int1_shadow(void)
{
    static const lib_u8 preceding[][2] = {{0x90u, 0u}, {0xfbu, 0u}, {0x8eu, 0xd0u}};

    for (lib_u8 instruction = 0u; instruction < 3u; ++instruction)
    for (lib_u8 rf = 0u; rf < 2u; ++rf) {
        x86_core_soft_test_cpu_support_instruction_fixture fixture;
        x86_core_soft_cpu_registers before, after;
        const lib_u16 handler[] = {0x100u, 0u};
        const lib_u8 length = instruction == 2u ? 2u : 1u;
        const lib_bool breakpoint = instruction != 2u && !rf;
        const lib_u32 point = length + (breakpoint ? 0u : 1u);
        lib_u8 code[3];
        lib_u16 frame[3];

        x86_core_soft_test_cpu_support_instruction_prepare(&fixture, X86_CORE_BASE_CPU_PROFILE_80486SX);
        fixture.cpu.data.esp = 0x800u;
        fixture.cpu.data.eax = 0u;
        fixture.cpu.data.dr0 = length;
        fixture.cpu.data.dr7 = 0x2401u;
        lib_memory_copy(fixture.memory + 4u, handler, sizeof(handler));
        lib_memory_copy(code, preceding[instruction], length);
        code[length] = 0xf1u;
        if (x86_core_soft_test_cpu_support_instruction_run(&fixture, code, length + 1u, &after) != LIB_STATUS_OK ||
            fixture.fault.valid || fixture.delivered_exception.valid || after.data.eip != length)
            return LIB_FALSE;
        fixture.cpu.data.eflags |= X86_CORE_SOFT_CPU_VCPU_EFLAGS_TF | (rf ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF : 0u);
        before = fixture.cpu;
        x86_core_soft_cpu_execution_refresh(&fixture.execution);
        if (fixture.fault.valid || !fixture.delivered_exception.valid ||
            fixture.delivered_exception.exception_mask != X86_CORE_BASE_VCPUINS_EXCEPT_DB ||
            fixture.delivered_exception.point.eip != point ||
            fixture.cpu.data.dr6 != (before.data.dr6 | (breakpoint ? 1u : 0u)) ||
            fixture.cpu.data.dr7 != 0x401u || fixture.cpu.data.eip != 0x100u ||
            fixture.cpu.data.esp != 0x7fau || fixture.execution.debug_trap_pending ||
            fixture.execution.debug_trap_cause != 0u) {
            lib_c_printf("INT1 shadow: preceding=%u rf=%u point=%x dr6=%x sp=%x\n",
                (lib_u32)instruction, (lib_u32)rf, fixture.delivered_exception.point.eip,
                fixture.cpu.data.dr6, fixture.cpu.data.esp);
            return LIB_FALSE;
        }
        lib_memory_copy(frame, fixture.memory + 0x7fau, sizeof(frame));
        if (frame[0] != point || frame[1] != 0u) return LIB_FALSE;
    }
    return LIB_TRUE;
}

int main(void)
{
    if (!x86_core_soft_test_cpu_debug_state_test_int1()) return 1;
    if (!x86_core_soft_test_cpu_debug_state_test_int1_entry_failures()) return 1;
    if (!x86_core_soft_test_cpu_debug_state_test_int1_shadow()) return 1;
    if (!x86_core_soft_test_cpu_debug_state_test_sx_dr_aliases()) return 1;
    if (!x86_core_soft_test_cpu_debug_state_test_general_detect()) return 1;
    if (!x86_core_soft_test_cpu_debug_state_test_general_detect_priority()) return 1;
    if (!x86_core_soft_test_cpu_debug_state_test_trap_clears_general_detect()) return 1;
    if (!x86_core_soft_test_cpu_debug_state_test_ss_shadow()) return 1;
    if (!x86_core_soft_test_cpu_debug_state_test_popf_completion()) return 1;
    if (!x86_core_soft_test_cpu_debug_state_test_mov_dr()) {
        lib_c_printf("debug-state stage=mov-dr\n");
        return 1;
    }
    for (x86_core_base_cpu_profile profile = X86_CORE_BASE_CPU_PROFILE_80386;
         profile <= X86_CORE_BASE_CPU_PROFILE_80486SX; ++profile) {
        if (!x86_core_soft_test_cpu_debug_state_test_shadow_fault_boundary(profile) ||
            !x86_core_soft_test_cpu_debug_state_test_comparator_status(profile) ||
            !x86_core_soft_test_cpu_debug_state_test_iret_completion(profile) ||
            !x86_core_soft_test_cpu_debug_state_test_ordinary_transfer_rf(profile) ||
            !x86_core_soft_test_cpu_debug_state_test_rf_images(profile) ||
            !x86_core_soft_test_cpu_debug_state_test_debug_exceptions(profile) ||
            !x86_core_soft_test_cpu_debug_state_test_data_breakpoints(profile)) {
            lib_c_printf("debug-state completion profile=%u\n", (unsigned)profile);
            return 1;
        }
    }
    lib_c_printf("DEBUG-STATE:OK\n");
    return 0;
}
