#include "lib/types/memory_interface.h"
#include "support/cpu_task_switch16_fixture.h"
#include "x86-core-soft/cpu/cpu_timing.h"
#include "lib/types/file_interface.h"

static lib_bool x86_core_soft_test_cpu_task16_expect_success(x86_core_base_cpu_profile profile,
    x86_core_soft_test_cpu_support_task16_case test_case)
{
    x86_core_soft_test_cpu_support_instruction_fixture fixture;
    x86_core_soft_cpu_registers after = {0};
    lib_u16 marker = 0u;

    x86_core_soft_test_cpu_support_task16_prepare(&fixture, profile, test_case);
    for (lib_u8 step = 0u; step < 8u; ++step) {
        x86_core_soft_cpu_execution_refresh(&fixture.execution);
        if (profile == X86_CORE_BASE_CPU_PROFILE_80486SX &&
            fixture.execution.instruction_task_switched &&
            test_case != X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_INDIRECT) {
            lib_u64 ticks = 0u;
            lib_bool modeled = LIB_FALSE;

            /* E-8/E-9 transfer penalty 3 plus E-13 incoming TSS16 penalty 31. */
            if (!x86_core_soft_cpu_80486_memory_penalty(&fixture.execution,
                    &ticks, &modeled,
                    x86_core_soft_test_cpu_support_instruction_fixture_prefixes(&fixture.execution)) ||
                ticks != 34u || !modeled) return LIB_FALSE;
        }
    }
    after = fixture.cpu;
    lib_memory_copy(&marker, fixture.memory + X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_DATA_BASE,
        sizeof(marker));
    if (!fixture.fault.valid && !fixture.delivered_exception.valid &&
        after.data.flagHalt && after.data.tr.selector == 0x30u &&
        after.data.ax == 0x2222u && marker == 0x2222u &&
        (fixture.memory[X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_GDT_BASE + 0x2du] ==
            ((test_case == X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_CALL || test_case == X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_GATE) ?
                0x83u : 0x81u)) &&
        fixture.memory[X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_GDT_BASE + 0x35u] == 0x83u &&
        ((test_case != X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_CALL && test_case != X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_GATE) ||
            (fixture.memory[X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_B_BASE] == 0x28u &&
                fixture.memory[X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_B_BASE + 1u] == 0u &&
                (after.data.eflags & X86_CORE_SOFT_CPU_VCPU_EFLAGS_NT) != 0u))) return LIB_TRUE;
    lib_c_fprintf(lib_c_stderr, "task16 success profile=%u case=%u halt=%u tr=%04x ax=%04x marker=%04x fault=%u delivered=%u busy=%02x/%02x\n",
        (unsigned)profile, (unsigned)test_case, (unsigned)after.data.flagHalt,
        after.data.tr.selector, after.data.ax, marker, (unsigned)fixture.fault.valid,
        (unsigned)fixture.delivered_exception.valid,
        fixture.memory[X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_GDT_BASE + 0x2du],
        fixture.memory[X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_GDT_BASE + 0x35u]);
    return LIB_FALSE;
}

static lib_bool x86_core_soft_test_cpu_task16_expect_fault(x86_core_base_cpu_profile profile,
    x86_core_soft_test_cpu_support_task16_case test_case, lib_u32 mask, lib_u16 code)
{
    x86_core_soft_test_cpu_support_instruction_fixture fixture;
    const x86_core_base_cpu_fault_snapshot *snapshot;

    x86_core_soft_test_cpu_support_task16_prepare(&fixture, profile, test_case);
    x86_core_soft_test_cpu_support_task16_refresh(&fixture, 4u);
    if (test_case == X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_LDT_NOT_PRESENT) {
        if (!fixture.fault.valid && fixture.delivered_exception.valid &&
            (fixture.delivered_exception.exception_mask & X86_CORE_BASE_VCPUINS_EXCEPT_NP) != 0u &&
            fixture.cpu.data.tr.selector == 0x48u) return LIB_TRUE;
        lib_c_fprintf(lib_c_stderr, "task16 late LDT fault=%u/%x delivered=%u/%x tr=%04x ip=%04x\n",
            (unsigned)fixture.fault.valid, (unsigned)fixture.fault.exception_mask,
            (unsigned)fixture.delivered_exception.valid,
            (unsigned)fixture.delivered_exception.exception_mask,
            fixture.cpu.data.tr.selector, fixture.cpu.data.ip);
        return LIB_FALSE;
    }
    snapshot = fixture.fault.valid ? &fixture.fault : &fixture.delivered_exception;
    if (snapshot->valid && (snapshot->exception_mask & mask) != 0u &&
        snapshot->exception_code == code && fixture.cpu.data.tr.selector == 0x28u)
        return LIB_TRUE;
    lib_c_fprintf(lib_c_stderr, "task16 fault profile=%u case=%u fault=%u/%x/%04x delivered=%u/%x/%04x expected=%x/%04x tr=%04x\n",
        (unsigned)profile, (unsigned)test_case, (unsigned)fixture.fault.valid,
        (unsigned)fixture.fault.exception_mask, fixture.fault.exception_code,
        (unsigned)fixture.delivered_exception.valid,
        (unsigned)fixture.delivered_exception.exception_mask,
        fixture.delivered_exception.exception_code, (unsigned)mask, code,
        fixture.cpu.data.tr.selector);
    return LIB_FALSE;
}

static lib_bool x86_core_soft_test_cpu_task16_expect_ldt(x86_core_base_cpu_profile profile)
{
    x86_core_soft_test_cpu_support_instruction_fixture fixture;
    x86_core_soft_cpu_registers after = {0};

    x86_core_soft_test_cpu_support_task16_prepare(&fixture, profile, X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_LDT);
    x86_core_soft_test_cpu_support_task16_refresh(&fixture, 8u);
    after = fixture.cpu;
    return !fixture.fault.valid && after.data.flagHalt &&
        after.data.ldtr.flagValid && after.data.ldtr.selector == 0x40u &&
        after.data.ldtr.base == 0x0900u && after.data.ldtr.limit == 0x17u &&
        after.data.cs.selector == 0x0cu && after.data.ss.selector == 0x14u &&
        after.data.ds.selector == 0x14u && after.data.es.selector == 0x14u;
}

static lib_bool x86_core_soft_test_cpu_task16_expect_ring3(x86_core_base_cpu_profile profile)
{
    x86_core_soft_test_cpu_support_instruction_fixture fixture;
    x86_core_soft_cpu_registers after = {0};

    x86_core_soft_test_cpu_support_task16_prepare(&fixture, profile, X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_RING3);
    x86_core_soft_test_cpu_support_task16_refresh(&fixture, 8u);
    after = fixture.cpu;
    return !fixture.fault.valid && !fixture.delivered_exception.valid &&
        !after.data.flagHalt && after.data.tr.selector == 0x30u &&
        after.data.cs.selector == 0x53u && after.data.cs.dpl == 3u &&
        after.data.ss.selector == 0x5bu && after.data.ds.selector == 0x5bu &&
        after.data.es.selector == 0x5bu && after.data.ax == 0x2222u;
}

static lib_bool x86_core_soft_test_cpu_task16_expect_ring3_source_direct(
    x86_core_base_cpu_profile profile)
{
    x86_core_soft_test_cpu_support_instruction_fixture fixture;
    x86_core_soft_cpu_registers after = {0};

    x86_core_soft_test_cpu_support_task16_prepare(&fixture, profile, X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_RING3_SOURCE_DIRECT);
    x86_core_soft_test_cpu_support_task16_refresh(&fixture, 10u);
    after = fixture.cpu;
    return !fixture.fault.valid && !fixture.delivered_exception.valid &&
        !after.data.flagHalt && after.data.tr.selector == 0x4bu &&
        after.data.cs.selector == 0x53u && after.data.cs.dpl == 3u &&
        after.data.ss.selector == 0x5bu && after.data.ds.selector == 0x5bu &&
        after.data.es.selector == 0x5bu && after.data.eip == 0x1a0u &&
        fixture.memory[X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_GDT_BASE + 0x35u] == 0x81u &&
        fixture.memory[X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_GDT_BASE + 0x4du] == 0xe3u;
}

static lib_bool x86_core_soft_test_cpu_task16_expect_ring3_source_call(
    x86_core_base_cpu_profile profile)
{
    x86_core_soft_test_cpu_support_instruction_fixture fixture;
    x86_core_soft_cpu_registers after = {0};
    lib_u16 backlink = 0u;

    x86_core_soft_test_cpu_support_task16_prepare(&fixture, profile, X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_RING3_SOURCE_CALL);
    x86_core_soft_test_cpu_support_task16_refresh(&fixture, 10u);
    after = fixture.cpu;
    lib_memory_copy(&backlink, fixture.memory + 0x0800u, sizeof(backlink));
    return !fixture.fault.valid && !fixture.delivered_exception.valid &&
        !after.data.flagHalt && after.data.tr.selector == 0x4bu &&
        after.data.cs.selector == 0x53u && after.data.cs.dpl == 3u &&
        after.data.ss.selector == 0x5bu && after.data.ds.selector == 0x5bu &&
        after.data.es.selector == 0x5bu && after.data.eip == 0x1a0u &&
        (after.data.eflags & X86_CORE_SOFT_CPU_VCPU_EFLAGS_NT) != 0u && backlink == 0x30u &&
        fixture.memory[X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_GDT_BASE + 0x35u] == 0x83u &&
        fixture.memory[X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_GDT_BASE + 0x4du] == 0xe3u;
}

static lib_bool x86_core_soft_test_cpu_task16_expect_ring3_source_gate_call(
    x86_core_base_cpu_profile profile)
{
    x86_core_soft_test_cpu_support_instruction_fixture fixture;
    x86_core_soft_cpu_registers after = {0};
    lib_u16 backlink = 0u;

    x86_core_soft_test_cpu_support_task16_prepare(&fixture, profile, X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_RING3_SOURCE_GATE_CALL);
    x86_core_soft_test_cpu_support_task16_refresh(&fixture, 10u);
    after = fixture.cpu;
    lib_memory_copy(&backlink, fixture.memory + 0x0800u, sizeof(backlink));
    return !fixture.fault.valid && !fixture.delivered_exception.valid &&
        !after.data.flagHalt && after.data.tr.selector == 0x48u &&
        after.data.cs.selector == 0x53u && after.data.cs.dpl == 3u &&
        after.data.ss.selector == 0x5bu && after.data.ds.selector == 0x5bu &&
        after.data.es.selector == 0x5bu && after.data.eip == 0x1a0u &&
        (after.data.eflags & X86_CORE_SOFT_CPU_VCPU_EFLAGS_NT) != 0u && backlink == 0x30u &&
        fixture.memory[X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_GDT_BASE + 0x35u] == 0x83u &&
        fixture.memory[X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_GDT_BASE + 0x4du] == 0xe3u;
}

static lib_bool x86_core_soft_test_cpu_task16_expect_ring3_source_gate_jump(
    x86_core_base_cpu_profile profile)
{
    x86_core_soft_test_cpu_support_instruction_fixture fixture;
    x86_core_soft_cpu_registers after = {0};

    x86_core_soft_test_cpu_support_task16_prepare(&fixture, profile, X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_RING3_SOURCE_GATE_JUMP);
    x86_core_soft_test_cpu_support_task16_refresh(&fixture, 10u);
    after = fixture.cpu;
    return !fixture.fault.valid && !fixture.delivered_exception.valid &&
        !after.data.flagHalt && after.data.tr.selector == 0x48u &&
        after.data.cs.selector == 0x53u && after.data.cs.dpl == 3u &&
        after.data.ss.selector == 0x5bu && after.data.ds.selector == 0x5bu &&
        after.data.es.selector == 0x5bu && after.data.eip == 0x1a0u &&
        (after.data.eflags & X86_CORE_SOFT_CPU_VCPU_EFLAGS_NT) == 0u &&
        fixture.memory[X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_GDT_BASE + 0x35u] == 0x81u &&
        fixture.memory[X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_GDT_BASE + 0x4du] == 0xe3u;
}

static lib_bool x86_core_soft_test_cpu_task16_expect_ring3_source_gate_privilege(
    x86_core_base_cpu_profile profile)
{
    x86_core_soft_test_cpu_support_instruction_fixture fixture;
    x86_core_soft_cpu_registers after = {0};
    lib_u8 step;

    x86_core_soft_test_cpu_support_task16_prepare(&fixture, profile,
        X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_RING3_SOURCE_GATE_PRIVILEGE);
    for (step = 0u; step < 10u && !fixture.delivered_exception.valid; ++step)
        x86_core_soft_test_cpu_support_task16_refresh(&fixture, 1u);
    after = fixture.cpu;
    return !fixture.fault.valid && fixture.delivered_exception.valid &&
        (fixture.delivered_exception.exception_mask & X86_CORE_BASE_VCPUINS_EXCEPT_GP) != 0u &&
        after.data.tr.selector == 0x30u &&
        fixture.memory[X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_GDT_BASE + 0x35u] == 0x83u &&
        fixture.memory[X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_GDT_BASE + 0x4du] == 0xe1u;
}

static lib_bool x86_core_soft_test_cpu_task16_expect_readable_code_data(
    x86_core_base_cpu_profile profile)
{
    x86_core_soft_test_cpu_support_instruction_fixture fixture;
    x86_core_soft_cpu_registers after = {0};

    x86_core_soft_test_cpu_support_task16_prepare(&fixture, profile, X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_READABLE_CODE_DATA);
    x86_core_soft_test_cpu_support_task16_refresh(&fixture, 8u);
    after = fixture.cpu;
    return !fixture.fault.valid && !fixture.delivered_exception.valid &&
        after.data.flagHalt && after.data.tr.selector == 0x30u &&
        after.data.es.selector == 0x08u && after.data.ds.selector == 0x08u;
}

static lib_bool x86_core_soft_test_cpu_task16_expect_nested_return(x86_core_base_cpu_profile profile)
{
    x86_core_soft_test_cpu_support_instruction_fixture fixture;
    x86_core_soft_cpu_registers after = {0};

    x86_core_soft_test_cpu_support_task16_prepare(&fixture, profile, X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_NESTED_RETURN);
    x86_core_soft_test_cpu_support_task16_refresh(&fixture, 8u);
    after = fixture.cpu;
    return !fixture.fault.valid && !fixture.delivered_exception.valid &&
        after.data.flagHalt && after.data.eip == 9u && after.data.tr.selector == 0x28u &&
        (after.data.eflags & X86_CORE_SOFT_CPU_VCPU_EFLAGS_NT) == 0u &&
        after.data.eax == (profile >= X86_CORE_BASE_CPU_PROFILE_80386 ?
            0xffff1111u : 0x1111u) &&
        fixture.memory[X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_GDT_BASE + 0x2du] == 0x83u &&
        fixture.memory[X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_GDT_BASE + 0x35u] == 0x81u;
}

static lib_bool x86_core_soft_test_cpu_task16_expect_gate_rejection(
    x86_core_base_cpu_profile profile, x86_core_soft_test_cpu_support_task16_case test_case, lib_u32 mask)
{
    x86_core_soft_test_cpu_support_instruction_fixture fixture;
    const x86_core_base_cpu_fault_snapshot *snapshot;

    x86_core_soft_test_cpu_support_task16_prepare(&fixture, profile, test_case);
    x86_core_soft_test_cpu_support_task16_refresh(&fixture, 4u);
    snapshot = fixture.fault.valid ? &fixture.fault : &fixture.delivered_exception;
    if (snapshot->valid && (snapshot->exception_mask & mask) != 0u &&
        fixture.cpu.data.tr.selector == 0x28u && fixture.cpu.data.ax == 0x1111u)
        return LIB_TRUE;
    lib_c_fprintf(lib_c_stderr, "task16 gate profile=%u case=%u fault=%u/%x delivered=%u/%x expected=%x tr=%04x ax=%04x\n",
        (unsigned)profile, (unsigned)test_case, (unsigned)fixture.fault.valid,
        (unsigned)fixture.fault.exception_mask,
        (unsigned)fixture.delivered_exception.valid,
        (unsigned)fixture.delivered_exception.exception_mask, (unsigned)mask,
        fixture.cpu.data.tr.selector, fixture.cpu.data.ax);
    return LIB_FALSE;
}

static lib_bool x86_core_soft_test_cpu_task16_expect_stack_limit(x86_core_base_cpu_profile profile)
{
    x86_core_soft_test_cpu_support_instruction_fixture fixture;
    const x86_core_base_cpu_fault_snapshot *snapshot;
    /* SS entry is absent and the same invalid stack cannot enter DF. */
    const lib_u32 expected = X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN;

    x86_core_soft_test_cpu_support_task16_prepare(&fixture, profile, X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_STACK_LIMIT);
    x86_core_soft_test_cpu_support_task16_refresh(&fixture, 4u);
    snapshot = fixture.fault.valid ? &fixture.fault : &fixture.delivered_exception;
    if (x86_core_soft_cpu_is_shutdown(&fixture.execution) && !fixture.fault.valid &&
        snapshot->valid && (snapshot->exception_mask & expected) != 0u &&
        snapshot->exception_code == 0u && fixture.cpu.data.tr.selector == 0x30u &&
        fixture.cpu.data.sp == 0u) return LIB_TRUE;
    lib_c_fprintf(lib_c_stderr, "task16 stack profile=%u fault=%u/%x delivered=%u/%x expected=%x tr=%04x sp=%04x\n",
        (unsigned)profile, (unsigned)fixture.fault.valid,
        (unsigned)fixture.fault.exception_mask,
        (unsigned)fixture.delivered_exception.valid,
        (unsigned)fixture.delivered_exception.exception_mask, (unsigned)expected,
        fixture.cpu.data.tr.selector, fixture.cpu.data.sp);
    return LIB_FALSE;
}

static lib_bool x86_core_soft_test_cpu_task16_expect_idt_gate(x86_core_base_cpu_profile profile)
{
    x86_core_soft_test_cpu_support_instruction_fixture fixture;
    x86_core_soft_cpu_registers after = {0};
    lib_u16 marker = 0u;

    x86_core_soft_test_cpu_support_task16_prepare(&fixture, profile, X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_IDT_GATE);
    x86_core_soft_test_cpu_support_task16_refresh(&fixture, 8u);
    after = fixture.cpu;
    lib_memory_copy(&marker, fixture.memory + X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_DATA_BASE,
        sizeof(marker));
    return !fixture.fault.valid && !fixture.delivered_exception.valid &&
        after.data.flagHalt && after.data.eip == 0x107u &&
        after.data.tr.selector == 0x30u && marker == 0x2222u &&
        (after.data.eflags & X86_CORE_SOFT_CPU_VCPU_EFLAGS_NT) != 0u &&
        fixture.memory[X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_B_BASE] == 0x28u &&
        fixture.memory[X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_GDT_BASE + 0x2du] == 0x83u &&
        fixture.memory[X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_GDT_BASE + 0x35u] == 0x83u;
}

static lib_bool x86_core_soft_test_cpu_task16_expect_double_fault_gate(x86_core_base_cpu_profile profile)
{
    x86_core_soft_test_cpu_support_instruction_fixture fixture;
    x86_core_soft_cpu_registers after = {0};
    lib_u16 marker = 0u;

    x86_core_soft_test_cpu_support_task16_prepare(&fixture, profile, X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_DOUBLE_FAULT_GATE);
    x86_core_soft_test_cpu_support_task16_refresh(&fixture, 8u);
    after = fixture.cpu;
    lib_memory_copy(&marker, fixture.memory + X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_DATA_BASE,
        sizeof(marker));
    return !fixture.fault.valid && fixture.delivered_exception.valid &&
        fixture.delivered_exception.exception_mask == X86_CORE_BASE_VCPUINS_EXCEPT_DF &&
        after.data.flagHalt && after.data.eip == 0x107u &&
        after.data.tr.selector == 0x30u && marker == 0x2222u &&
        (after.data.eflags & X86_CORE_SOFT_CPU_VCPU_EFLAGS_NT) != 0u &&
        fixture.memory[X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_B_BASE] == 0x28u;
}

static lib_bool x86_core_soft_test_cpu_task16_completion_flags(void)
{
    static const x86_core_soft_test_cpu_support_task16_case cases[] = {X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_DIRECT, X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_CALL,
        X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_GATE, X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_IDT_GATE};
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386,
        X86_CORE_BASE_CPU_PROFILE_80486SX
    };
    lib_size index, profile;
    lib_u8 old_tf, new_tf, old_rf;

    for (profile = 0u; profile < sizeof(profiles) / sizeof(profiles[0]); ++profile)
    for (index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index)
    for (old_tf = 0u; old_tf < 2u; ++old_tf)
    for (new_tf = 0u; new_tf < 2u; ++new_tf)
    for (old_rf = 0u; old_rf <= (profiles[profile] >= X86_CORE_BASE_CPU_PROFILE_80386);
         ++old_rf)
    for (lib_u8 upper = 0u; upper <
        (profiles[profile] == X86_CORE_BASE_CPU_PROFILE_80486SX ? 16u : 1u); ++upper)
    for (lib_u8 reserved = 0u; reserved <
        (profiles[profile] == X86_CORE_BASE_CPU_PROFILE_80486SX ? 2u : 1u); ++reserved) {
        x86_core_soft_test_cpu_support_instruction_fixture fixture;
        const lib_u16 incoming = (lib_u16)((reserved ? 0x8028u : 2u) |
            (new_tf ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_TF : 0u));
        const lib_u32 high_flags = ((upper & 1u) ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_AC : 0u) |
            ((upper & 2u) ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_ID : 0u) |
            ((upper & 4u) ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_VIF : 0u) |
            ((upper & 8u) ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_VIP : 0u);
        lib_u16 saved_flags;

        x86_core_soft_test_cpu_support_task16_prepare(&fixture, profiles[profile], cases[index]);
        x86_core_soft_test_cpu_support_task16_refresh(&fixture, 1u);
        fixture.cpu.data.eflags = 2u | (old_tf ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_TF : 0u) |
            (old_rf ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF : 0u) | high_flags;
        fixture.cpu.data.cr4 = profiles[profile] == X86_CORE_BASE_CPU_PROFILE_80486SX ?
            X86_CORE_SOFT_CPU_VCPU_CR4_VME : 0u;
        lib_memory_copy(fixture.memory + X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_B_BASE + 0x10u,
            &incoming, sizeof(incoming));
        x86_core_soft_test_cpu_support_task16_refresh(&fixture, 1u);
        lib_memory_copy(&saved_flags, fixture.memory + X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_A_BASE + 0x10u,
            sizeof(saved_flags));
        if (fixture.execution.stop_requested || fixture.fault.valid ||
            fixture.delivered_exception.valid || fixture.execution.debug_trap_pending ||
            fixture.cpu.data.tr.selector != 0x30u || fixture.cpu.data.eip != 0x100u ||
            fixture.cpu.data.eflags != (lib_u32)((incoming & 0x7fd5u) | 2u |
                (index ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_NT : 0u)) ||
            fixture.cpu.data.cr4 != (profiles[profile] == X86_CORE_BASE_CPU_PROFILE_80486SX ?
                X86_CORE_SOFT_CPU_VCPU_CR4_VME : 0u) ||
            saved_flags != (lib_u16)(2u | (old_tf ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_TF : 0u))) return LIB_FALSE;
    }
    return LIB_TRUE;
}

static lib_bool x86_core_soft_test_cpu_task16_debug_local_enables(x86_core_base_cpu_profile profile)
{
    static const struct {
        x86_core_soft_test_cpu_support_task16_case test_case;
        lib_u16 task;
        lib_bool switched;
    } cases[] = {
        {X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_DIRECT, 0x30u, LIB_TRUE},
        {X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_INDIRECT, 0x30u, LIB_TRUE},
        {X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_CALL, 0x30u, LIB_TRUE},
        {X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_GATE, 0x30u, LIB_TRUE},
        {X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_NESTED_RETURN, 0x28u, LIB_TRUE},
        {X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_IDT_GATE, 0x30u, LIB_TRUE},
        {X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_LDT_NOT_PRESENT, 0x48u, LIB_TRUE},
        {X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_INVALID, 0x28u, LIB_FALSE},
        {X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_NOT_PRESENT, 0x28u, LIB_FALSE},
        {X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_BUSY, 0x28u, LIB_FALSE},
        {X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_SHORT, 0x28u, LIB_FALSE}
    };

    for (lib_size index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index) {
        x86_core_soft_test_cpu_support_instruction_fixture fixture;
        const lib_u32 expected = cases[index].switched ? 0x4aau : 0x4ffu;

        x86_core_soft_test_cpu_support_task16_prepare(&fixture, profile, cases[index].test_case);
        fixture.cpu.data.dr0 = 0xfffffff0u;
        fixture.cpu.data.dr1 = 0xfffffff4u;
        fixture.cpu.data.dr2 = 0xfffffff8u;
        fixture.cpu.data.dr3 = 0xfffffffcu;
        fixture.cpu.data.dr7 = 0x4ffu;
        if (cases[index].test_case == X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_NESTED_RETURN) {
            x86_core_soft_test_cpu_support_task16_refresh(&fixture, 2u);
            if (fixture.cpu.data.tr.selector != 0x30u) return LIB_FALSE;
            fixture.cpu.data.dr7 = 0x4ffu;
        }
        x86_core_soft_test_cpu_support_task16_refresh(&fixture, 8u);
        if (fixture.cpu.data.tr.selector != cases[index].task ||
            fixture.cpu.data.dr7 != expected ||
            fixture.cpu.data.dr0 != 0xfffffff0u ||
            fixture.cpu.data.dr1 != 0xfffffff4u ||
            fixture.cpu.data.dr2 != 0xfffffff8u ||
            fixture.cpu.data.dr3 != 0xfffffffcu) {
            lib_c_fprintf(lib_c_stderr,
                "task16 debug profile=%u case=%u tr=%04x dr7=%08x expected=%08x\n",
                (unsigned)profile, (unsigned)cases[index].test_case,
                fixture.cpu.data.tr.selector, (unsigned)fixture.cpu.data.dr7,
                (unsigned)expected);
            return LIB_FALSE;
        }
    }
    return LIB_TRUE;
}

int main(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386,
        X86_CORE_BASE_CPU_PROFILE_80486SX
    };
    static const x86_core_soft_test_cpu_support_task16_case success[] = {
        X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_DIRECT, X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_INDIRECT, X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_CALL, X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_GATE
    };
    static const struct {
        x86_core_soft_test_cpu_support_task16_case test_case;
        lib_u32 exception;
        lib_u16 error;
    } faults[] = {
        {X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_INVALID,X86_CORE_BASE_VCPUINS_EXCEPT_GP,0x0040u},
        {X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_NOT_PRESENT,X86_CORE_BASE_VCPUINS_EXCEPT_NP,0x0030u},
        {X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_BUSY,X86_CORE_BASE_VCPUINS_EXCEPT_GP,0x0030u},
        {X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_SHORT,X86_CORE_BASE_VCPUINS_EXCEPT_TS,0x0030u},
        {X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_LDT_NOT_PRESENT,X86_CORE_BASE_VCPUINS_EXCEPT_NP,0x0040u}
    };
    lib_bool failed = !x86_core_soft_test_cpu_task16_completion_flags();

    for (lib_size index = 0u; index < sizeof(profiles) / sizeof(profiles[0]); ++index) {
        const x86_core_base_cpu_profile profile = profiles[index];

        for (lib_size form = 0u; form < sizeof(success) / sizeof(success[0]); ++form)
            failed |= !x86_core_soft_test_cpu_task16_expect_success(profile, success[form]);
        failed |= !x86_core_soft_test_cpu_task16_expect_ldt(profile);
        failed |= !x86_core_soft_test_cpu_task16_expect_ring3(profile);
        failed |= !x86_core_soft_test_cpu_task16_expect_ring3_source_direct(profile);
        failed |= !x86_core_soft_test_cpu_task16_expect_ring3_source_call(profile);
        failed |= !x86_core_soft_test_cpu_task16_expect_ring3_source_gate_jump(profile);
        failed |= !x86_core_soft_test_cpu_task16_expect_ring3_source_gate_privilege(profile);
        failed |= !x86_core_soft_test_cpu_task16_expect_ring3_source_gate_call(profile);
        failed |= !x86_core_soft_test_cpu_task16_expect_readable_code_data(profile);
        failed |= !x86_core_soft_test_cpu_task16_expect_nested_return(profile);
        failed |= !x86_core_soft_test_cpu_task16_expect_gate_rejection(profile,
            X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_GATE_PRIVILEGE, X86_CORE_BASE_VCPUINS_EXCEPT_GP);
        failed |= !x86_core_soft_test_cpu_task16_expect_gate_rejection(profile,
            X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_GATE_NOT_PRESENT, X86_CORE_BASE_VCPUINS_EXCEPT_DF);
        failed |= !x86_core_soft_test_cpu_task16_expect_stack_limit(profile);
        failed |= !x86_core_soft_test_cpu_task16_expect_idt_gate(profile);
        for (lib_size form = 0u; form < sizeof(faults) / sizeof(faults[0]); ++form)
            failed |= !x86_core_soft_test_cpu_task16_expect_fault(profile, faults[form].test_case,
                faults[form].exception, faults[form].error);
        if (profile >= X86_CORE_BASE_CPU_PROFILE_80386) {
            failed |= !x86_core_soft_test_cpu_task16_debug_local_enables(profile);
            failed |= !x86_core_soft_test_cpu_task16_expect_double_fault_gate(profile);
            failed |= !x86_core_soft_test_cpu_task16_expect_fault(profile,
                X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_LOCK, X86_CORE_BASE_VCPUINS_EXCEPT_GP, 0x0033u);
        }
    }
    if (failed) {
        lib_c_fprintf(lib_c_stderr, "%s", "TASK16:FAIL\n");
        return 1;
    }
    lib_c_printf("%s\n", "TASK16:OK");
    return 0;
}
