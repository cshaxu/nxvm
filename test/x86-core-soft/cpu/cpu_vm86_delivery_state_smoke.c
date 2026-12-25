#include "lib/types/memory_interface.h"
#include "support/cpu_instruction_fixture.h"
#include "lib/types/file_interface.h"

#define X86_CORE_SOFT_TEST_CPU_VM86_GDT_BASE 0x0300u
#define X86_CORE_SOFT_TEST_CPU_VM86_IDT_BASE 0x0400u
#define X86_CORE_SOFT_TEST_CPU_VM86_TSS_BASE 0x0600u
#define X86_CORE_SOFT_TEST_CPU_VM86_HANDLER_BASE 0x2100u
#define X86_CORE_SOFT_TEST_CPU_VM86_STACK_TOP 0x9000u
#define X86_CORE_SOFT_TEST_CPU_VM86_PAGE_DIRECTORY 0xa000u
#define X86_CORE_SOFT_TEST_CPU_VM86_PAGE_TABLE 0xb000u
#define X86_CORE_SOFT_TEST_CPU_VM86_PAGE_FLAGS 0x00000007u

/* Full cached CPU rollback belongs to the CPU owner, not the PC board. */
static lib_i32 x86_core_soft_test_cpu_vm86_delivery_prepare(x86_core_soft_test_cpu_support_instruction_fixture *state,
    x86_core_base_cpu_profile profile, lib_u8 vector)
{
    static const lib_u8 gdt[] = {
        0,0,0,0,0,0,0,0, 0xffu,0xffu,0,0x20u,0,0x9au,0x40u,0,
        0xffu,0xffu,0,0,0,0x92u,0xcfu,0, 0x67u,0,0,0x06u,0,0x8bu,0,0
    };
    lib_u8 idt[0x108u] = {0u};
    lib_u8 tss[12u] = {0u};
    lib_u32 esp0 = X86_CORE_SOFT_TEST_CPU_VM86_STACK_TOP;
    lib_u16 ss0 = 0x0010u;
    x86_core_soft_cpu_registers *cpu;

    x86_core_soft_test_cpu_support_instruction_prepare(state, profile);
    idt[vector * 8u] = 0u; idt[vector * 8u + 1u] = 0x01u;
    idt[vector * 8u + 2u] = 0x08u; idt[vector * 8u + 5u] = 0x8eu;
    idt[8u] = 0u; idt[9u] = 0x01u; idt[10u] = 0x08u; idt[13u] = 0x8eu;
    lib_memory_copy(&tss[4u], &esp0, sizeof(esp0)); lib_memory_copy(&tss[8u], &ss0, sizeof(ss0));
    lib_memory_copy(state->memory + X86_CORE_SOFT_TEST_CPU_VM86_GDT_BASE, gdt, sizeof(gdt));
    lib_memory_copy(state->memory + X86_CORE_SOFT_TEST_CPU_VM86_IDT_BASE, idt, sizeof(idt));
    lib_memory_copy(state->memory + X86_CORE_SOFT_TEST_CPU_VM86_TSS_BASE, tss, sizeof(tss));
    state->memory[X86_CORE_SOFT_TEST_CPU_VM86_HANDLER_BASE] = 0xf4u;
    cpu = &state->cpu;
    cpu->data.cr0 = X86_CORE_BASE_VCPU_CR0_PE;
    cpu->data.eflags = 2u | X86_CORE_BASE_CPU_DEBUG_EFLAGS_VM | X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF;
    cpu->data.idtr.flagValid = LIB_TRUE; cpu->data.idtr.sregtype = X86_CORE_SOFT_CPU_SREG_IDTR;
    cpu->data.idtr.base = X86_CORE_SOFT_TEST_CPU_VM86_IDT_BASE; cpu->data.idtr.limit = sizeof(idt) - 1u;
    cpu->data.gdtr.flagValid = LIB_TRUE; cpu->data.gdtr.sregtype = X86_CORE_SOFT_CPU_SREG_GDTR;
    cpu->data.gdtr.base = X86_CORE_SOFT_TEST_CPU_VM86_GDT_BASE; cpu->data.gdtr.limit = sizeof(gdt) - 1u;
    cpu->data.tr.flagValid = LIB_TRUE; cpu->data.tr.selector = 0x0018u; cpu->data.tr.sregtype = X86_CORE_SOFT_CPU_SREG_TR;
    cpu->data.tr.sys.type = X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TSS_32_BUSY; cpu->data.tr.base = X86_CORE_SOFT_TEST_CPU_VM86_TSS_BASE;
    cpu->data.tr.limit = sizeof(tss) - 1u; cpu->data.tr.dpl = 0u;
    cpu->data.cs.selector = 0x0200u; cpu->data.cs.base = 0x2000u; cpu->data.cs.limit = 0xffffu;
    cpu->data.ss.selector = 0x0300u; cpu->data.ss.base = 0x3000u; cpu->data.ss.limit = 0xffffu;
    cpu->data.ds.selector = 0x0400u; cpu->data.ds.base = 0x4000u; cpu->data.ds.limit = 0xffffu;
    cpu->data.es.selector = 0x0500u; cpu->data.es.base = 0x5000u; cpu->data.es.limit = 0xffffu;
    cpu->data.fs.selector = 0x0600u; cpu->data.fs.base = 0x6000u; cpu->data.fs.limit = 0xffffu;
    cpu->data.gs.selector = 0x0700u; cpu->data.gs.base = 0x7000u; cpu->data.gs.limit = 0xffffu;
    cpu->data.esp = 0x00001234u;
    cpu->data.cs.flagValid = LIB_TRUE; cpu->data.cs.sregtype = X86_CORE_SOFT_CPU_SREG_CODE; cpu->data.cs.dpl = 3u;
    cpu->data.cs.seg.executable = LIB_TRUE;
    cpu->data.ss.flagValid = LIB_TRUE; cpu->data.ss.sregtype = X86_CORE_SOFT_CPU_SREG_STACK; cpu->data.ss.dpl = 3u;
    cpu->data.ss.seg.data.writable = LIB_TRUE;
    cpu->data.ds.flagValid = LIB_TRUE; cpu->data.ds.sregtype = X86_CORE_SOFT_CPU_SREG_DATA; cpu->data.ds.dpl = 3u;
    cpu->data.es.flagValid = LIB_TRUE; cpu->data.es.sregtype = X86_CORE_SOFT_CPU_SREG_DATA; cpu->data.es.dpl = 3u;
    cpu->data.fs.flagValid = LIB_TRUE; cpu->data.fs.sregtype = X86_CORE_SOFT_CPU_SREG_DATA; cpu->data.fs.dpl = 3u;
    cpu->data.gs.flagValid = LIB_TRUE; cpu->data.gs.sregtype = X86_CORE_SOFT_CPU_SREG_DATA; cpu->data.gs.dpl = 3u;
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_vm86_delivery_expect_prepublication(x86_core_soft_test_cpu_support_instruction_fixture *state)
{
    const lib_u8 ud[] = {0x0fu,0x0bu};
    x86_core_soft_cpu_registers before, after;
    lib_u8 stack_before[40], stack_after[40];
    lib_memory_copy(state->memory + 0x2000u, ud, sizeof(ud));
    before = state->cpu;
    lib_memory_copy(stack_before, state->memory + X86_CORE_SOFT_TEST_CPU_VM86_STACK_TOP - 40u, sizeof(stack_before));
    x86_core_soft_cpu_execution_refresh(&state->execution);
    after = state->cpu;
    lib_memory_copy(stack_after, state->memory + X86_CORE_SOFT_TEST_CPU_VM86_STACK_TOP - 40u, sizeof(stack_after));
    return x86_core_soft_cpu_is_shutdown(&state->execution) &&
        !state->execution.stop_requested && !state->fault.valid &&
        state->delivered_exception.valid &&
        state->delivered_exception.exception_mask == X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN &&
        lib_memory_compare(&before, &after, sizeof(before)) == 0 &&
        lib_memory_compare(stack_before, stack_after, sizeof(stack_before)) == 0;
}
static lib_i32 x86_core_soft_test_cpu_vm86_delivery_invalid_gate(x86_core_base_cpu_profile profile)
{
    x86_core_soft_test_cpu_support_instruction_fixture state; lib_i32 failed = !x86_core_soft_test_cpu_vm86_delivery_prepare(&state, profile, 6u);
    if (!failed) {
        lib_u8 absent[8u] = {0u};
        failed |= x86_core_soft_test_cpu_support_instruction_memory_write(&state, X86_CORE_SOFT_TEST_CPU_VM86_IDT_BASE + 6u * 8u, absent,
            sizeof(absent)) != LIB_STATUS_OK || !x86_core_soft_test_cpu_vm86_delivery_expect_prepublication(&state);
    }
    return !failed;
}
static lib_i32 x86_core_soft_test_cpu_vm86_delivery_bad_gate_access(x86_core_base_cpu_profile profile, lib_u8 access)
{
    x86_core_soft_test_cpu_support_instruction_fixture state; lib_i32 failed = !x86_core_soft_test_cpu_vm86_delivery_prepare(&state, profile, 6u);
    if (!failed) {
        failed |= x86_core_soft_test_cpu_support_instruction_memory_write(&state, X86_CORE_SOFT_TEST_CPU_VM86_IDT_BASE + 6u * 8u + 5u,
            &access, sizeof(access)) != LIB_STATUS_OK ||
            !x86_core_soft_test_cpu_vm86_delivery_expect_prepublication(&state);
    }
    return !failed;
}
static lib_i32 x86_core_soft_test_cpu_vm86_delivery_invalid_tss(x86_core_base_cpu_profile profile)
{
    x86_core_soft_test_cpu_support_instruction_fixture state; lib_i32 failed = !x86_core_soft_test_cpu_vm86_delivery_prepare(&state, profile, 6u);
    if (!failed) {
        state.cpu.data.tr.flagValid = LIB_FALSE;
        failed |= !x86_core_soft_test_cpu_vm86_delivery_expect_prepublication(&state);
    }
    return !failed;
}
static lib_i32 x86_core_soft_test_cpu_vm86_delivery_bad_tss(x86_core_base_cpu_profile profile, lib_i32 short_tss)
{
    x86_core_soft_test_cpu_support_instruction_fixture state; lib_i32 failed = !x86_core_soft_test_cpu_vm86_delivery_prepare(&state, profile, 6u);
    if (!failed) {
        if (short_tss) state.cpu.data.tr.limit = 7u;
        else state.cpu.data.tr.sys.type = X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TSS_32_AVL;
        failed |= !x86_core_soft_test_cpu_vm86_delivery_expect_prepublication(&state);
    }
    return !failed;
}
static lib_i32 x86_core_soft_test_cpu_vm86_delivery_invalid_ss0(x86_core_base_cpu_profile profile)
{
    x86_core_soft_test_cpu_support_instruction_fixture state; lib_u16 ss0 = 0u;
    lib_i32 failed = !x86_core_soft_test_cpu_vm86_delivery_prepare(&state, profile, 6u);
    if (!failed) {
        failed |= x86_core_soft_test_cpu_support_instruction_memory_write(&state, X86_CORE_SOFT_TEST_CPU_VM86_TSS_BASE + 8u, &ss0,
            sizeof(ss0)) != LIB_STATUS_OK || !x86_core_soft_test_cpu_vm86_delivery_expect_prepublication(&state);
    }
    return !failed;
}
static lib_i32 x86_core_soft_test_cpu_vm86_delivery_bad_ss0(x86_core_base_cpu_profile profile, lib_u16 ss0, lib_u8 access,
    lib_u32 esp0)
{
    x86_core_soft_test_cpu_support_instruction_fixture state; lib_i32 failed = !x86_core_soft_test_cpu_vm86_delivery_prepare(&state, profile, 6u);
    if (!failed) {
        failed |= x86_core_soft_test_cpu_support_instruction_memory_write(&state, X86_CORE_SOFT_TEST_CPU_VM86_TSS_BASE + 4u, &esp0,
            sizeof(esp0)) != LIB_STATUS_OK || x86_core_soft_test_cpu_support_instruction_memory_write(&state,
            X86_CORE_SOFT_TEST_CPU_VM86_TSS_BASE + 8u, &ss0, sizeof(ss0)) != LIB_STATUS_OK ||
            x86_core_soft_test_cpu_support_instruction_memory_write(&state, X86_CORE_SOFT_TEST_CPU_VM86_GDT_BASE + 16u + 5u, &access,
            sizeof(access)) != LIB_STATUS_OK || !x86_core_soft_test_cpu_vm86_delivery_expect_prepublication(&state);
    }
    return !failed;
}
static lib_i32 x86_core_soft_test_cpu_vm86_delivery_short_stack(x86_core_base_cpu_profile profile)
{
    x86_core_soft_test_cpu_support_instruction_fixture state; lib_u8 limit_lo = 0x1fu;
    lib_u8 limit_hi = 0u; lib_u8 flags = 0x40u;
    lib_u32 esp0 = 0x00000020u;
    lib_i32 failed = !x86_core_soft_test_cpu_vm86_delivery_prepare(&state, profile, 6u);
    if (!failed) {
        failed |= x86_core_soft_test_cpu_support_instruction_memory_write(&state, X86_CORE_SOFT_TEST_CPU_VM86_TSS_BASE + 4u, &esp0,
            sizeof(esp0)) != LIB_STATUS_OK || x86_core_soft_test_cpu_support_instruction_memory_write(&state,
            X86_CORE_SOFT_TEST_CPU_VM86_GDT_BASE + 16u, &limit_lo, sizeof(limit_lo)) != LIB_STATUS_OK ||
            x86_core_soft_test_cpu_support_instruction_memory_write(&state, X86_CORE_SOFT_TEST_CPU_VM86_GDT_BASE + 17u, &limit_hi,
            sizeof(limit_hi)) != LIB_STATUS_OK || x86_core_soft_test_cpu_support_instruction_memory_write(&state,
            X86_CORE_SOFT_TEST_CPU_VM86_GDT_BASE + 22u, &flags, sizeof(flags)) != LIB_STATUS_OK ||
            !x86_core_soft_test_cpu_vm86_delivery_expect_prepublication(&state);
    }
    return !failed;
}

static lib_bool x86_core_soft_test_cpu_vm86_state_delivery(x86_core_base_cpu_profile profile, lib_u8 vector, const lib_u8 *code,
    lib_u8 bytes, lib_bool trap, lib_bool breakpoint)
{
    x86_core_soft_test_cpu_support_instruction_fixture state;
    lib_u32 frame[10] = {0};
    const lib_bool error_frame = vector == 13u;
    if (!x86_core_soft_test_cpu_vm86_delivery_prepare(&state, profile, vector)) return LIB_FALSE;
    lib_memory_copy(state.memory + 0x2000u, code, bytes);
    if (vector == 7u) state.cpu.data.cr0 |= X86_CORE_BASE_VCPU_CR0_EM;
    if (trap) state.cpu.data.eflags |= X86_CORE_SOFT_CPU_VCPU_EFLAGS_TF;
    if (breakpoint) {
        state.cpu.data.dr0 = 0x2000u;
        state.cpu.data.dr6 = 0u;
        state.cpu.data.dr7 = 1u;
    }
    x86_core_soft_cpu_execution_refresh(&state.execution);
    x86_core_soft_cpu_execution_refresh(&state.execution);
    lib_memory_copy(frame, state.memory + X86_CORE_SOFT_TEST_CPU_VM86_STACK_TOP -
        (error_frame ? 40u : 36u), sizeof(frame));
    return !state.execution.stop_requested && !state.fault.valid &&
        state.delivered_exception.valid &&
        state.delivered_exception.exception_mask == (1u << vector) &&
        (!error_frame || state.delivered_exception.exception_code == 0u) &&
        state.cpu.data.eip == 0x101u && state.cpu.data.cs.selector == 8u &&
        state.cpu.data.ss.selector == 0x10u &&
        !state.cpu.data.es.flagValid && !state.cpu.data.ds.flagValid &&
        !state.cpu.data.fs.flagValid && !state.cpu.data.gs.flagValid &&
        state.cpu.data.esp == X86_CORE_SOFT_TEST_CPU_VM86_STACK_TOP - (error_frame ? 40u : 36u) &&
        (state.cpu.data.eflags & (X86_CORE_SOFT_CPU_VCPU_EFLAGS_VM | X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_TF)) == 0u &&
        (!breakpoint || (state.cpu.data.dr6 & 1u) != 0u) &&
        (!error_frame || frame[0] == 0u) &&
        frame[error_frame ? 1u : 0u] == (trap ? 1u : 0u) &&
        frame[error_frame ? 2u : 1u] == 0x200u &&
        frame[error_frame ? 3u : 2u] == (2u | X86_CORE_SOFT_CPU_VCPU_EFLAGS_VM | X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF |
            (trap ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_TF : X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF)) &&
        frame[error_frame ? 4u : 3u] == 0x1234u &&
        frame[error_frame ? 5u : 4u] == 0x300u &&
        frame[error_frame ? 6u : 5u] == 0x500u &&
        frame[error_frame ? 7u : 6u] == 0x400u &&
        frame[error_frame ? 8u : 7u] == 0x600u &&
        frame[error_frame ? 9u : 8u] == 0x700u;
}

static lib_bool x86_core_soft_test_cpu_vm86_state_nmi(x86_core_base_cpu_profile profile, lib_bool masked)
{
    x86_core_soft_test_cpu_support_instruction_fixture state;
    const lib_u8 nop = 0x90u;
    if (!x86_core_soft_test_cpu_vm86_delivery_prepare(&state, profile, 2u)) return LIB_FALSE;
    state.memory[0x2000u] = nop;
    state.execution.nmi_pending = LIB_TRUE;
    state.execution.nmi_masked = masked;
    x86_core_soft_cpu_execution_refresh(&state.execution);
    if (!masked) x86_core_soft_cpu_execution_refresh(&state.execution);
    return !state.execution.stop_requested && !state.fault.valid &&
        state.execution.nmi_pending == masked &&
        state.cpu.data.eip == (masked ? 1u : 0x101u) &&
        state.cpu.data.cs.selector == (masked ? 0x200u : 8u) &&
        state.cpu.data.esp == (masked ? 0x1234u : X86_CORE_SOFT_TEST_CPU_VM86_STACK_TOP - 36u);
}

typedef struct x86_core_soft_test_cpu_vm86_irq_state {
    x86_core_soft_test_cpu_support_instruction_fixture fixture;
    lib_bool pending;
} x86_core_soft_test_cpu_vm86_irq_state;

static lib_bool x86_core_soft_test_cpu_vm86_irq_pending(void *opaque)
{
    return ((x86_core_soft_test_cpu_vm86_irq_state *)opaque)->pending;
}

static lib_status x86_core_soft_test_cpu_vm86_irq_acknowledge(void *opaque, lib_u8 *vector)
{
    ((x86_core_soft_test_cpu_vm86_irq_state *)opaque)->pending = LIB_FALSE;
    *vector = 0x20u;
    return LIB_STATUS_OK;
}

static lib_bool x86_core_soft_test_cpu_vm86_state_irq(x86_core_base_cpu_profile profile)
{
    x86_core_soft_test_cpu_vm86_irq_state state;
    const x86_core_base_cpu_instruction_timing timing = {.base_ticks = 1u};
    const x86_core_soft_cpu_bus_provider bus = {
        .read_memory = x86_core_soft_test_cpu_support_instruction_read,
        .write_memory = x86_core_soft_test_cpu_support_instruction_write,
        .interrupt_pending = x86_core_soft_test_cpu_vm86_irq_pending,
        .acknowledge_interrupt = x86_core_soft_test_cpu_vm86_irq_acknowledge,
        .special_cycle = x86_core_soft_test_cpu_support_instruction_special_cycle,
        .cancel_special_cycle = x86_core_soft_test_cpu_support_instruction_cancel_special_cycle
    };
    x86_core_soft_test_cpu_support_instruction_fixture *const fixture = &state.fixture;
    lib_u32 frame[9] = {0};
    if (!x86_core_soft_test_cpu_vm86_delivery_prepare(fixture, profile, 0x20u)) return LIB_FALSE;
    fixture->memory[0x2000u] = 0x90u;
    state.pending = LIB_TRUE;
    /* The first member is the CPU fixture consumed by its memory callbacks.
     * The bus owns the synthetic IRQ line; no PIC state is mirrored here. */
    x86_core_soft_cpu_execution_context_initialize(&fixture->execution,
        &fixture->cpu, &fixture->instructions, &bus, &state);
    x86_core_soft_cpu_execution_context_bind_profiles(&fixture->execution,
        profile, X86_CORE_BASE_FPU_PROFILE_NONE, LIB_FALSE,
        X86_CORE_BASE_CPU_PROTECTED_DATA_RELOAD_STRICT, &timing);
    x86_core_soft_cpu_execution_context_bind_diagnostic_provider(&fixture->execution,
        &x86_core_soft_test_cpu_support_instruction_diagnostics, fixture);
    x86_core_soft_cpu_execution_refresh(&fixture->execution);
    x86_core_soft_cpu_execution_refresh(&fixture->execution);
    lib_memory_copy(frame, fixture->memory + X86_CORE_SOFT_TEST_CPU_VM86_STACK_TOP - 36u, sizeof(frame));
    return !fixture->execution.stop_requested && !fixture->fault.valid &&
        !state.pending && !fixture->cpu.data.es.flagValid &&
        !fixture->cpu.data.ds.flagValid && !fixture->cpu.data.fs.flagValid &&
        !fixture->cpu.data.gs.flagValid && fixture->cpu.data.eip == 0x101u &&
        fixture->cpu.data.esp == X86_CORE_SOFT_TEST_CPU_VM86_STACK_TOP - 36u &&
        frame[0] == 1u && frame[1] == 0x200u &&
        frame[2] == (2u | X86_CORE_SOFT_CPU_VCPU_EFLAGS_VM | X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF) &&
        frame[3] == 0x1234u && frame[4] == 0x300u && frame[5] == 0x500u &&
        frame[6] == 0x400u && frame[7] == 0x600u && frame[8] == 0x700u;
}

lib_i32 main(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_80386, X86_CORE_BASE_CPU_PROFILE_80486SX
    };
    static const lib_u8 ud[] = {0x0fu,0x0bu};
    static const lib_u8 gp[] = {0xfau};
    static const lib_u8 nm[] = {0xd8u,0xc0u};
    static const lib_u8 nop[] = {0x90u};
    for (lib_size index = 0u; index < sizeof(profiles) / sizeof(profiles[0]); ++index) {
        const x86_core_base_cpu_profile profile = profiles[index];

        if (!x86_core_soft_test_cpu_vm86_state_irq(profile) || !x86_core_soft_test_cpu_vm86_state_nmi(profile, LIB_FALSE) ||
            !x86_core_soft_test_cpu_vm86_state_nmi(profile, LIB_TRUE) ||
            !x86_core_soft_test_cpu_vm86_state_delivery(profile, 6u, ud, sizeof(ud), LIB_FALSE, LIB_FALSE) ||
            !x86_core_soft_test_cpu_vm86_state_delivery(profile, 13u, gp, sizeof(gp), LIB_FALSE, LIB_FALSE) ||
            !x86_core_soft_test_cpu_vm86_state_delivery(profile, 7u, nm, sizeof(nm), LIB_FALSE, LIB_FALSE) ||
            !x86_core_soft_test_cpu_vm86_state_delivery(profile, 1u, nop, sizeof(nop), LIB_TRUE, LIB_FALSE) ||
            !x86_core_soft_test_cpu_vm86_state_delivery(profile, 1u, nop, sizeof(nop), LIB_FALSE, LIB_TRUE) ||
            !x86_core_soft_test_cpu_vm86_delivery_invalid_gate(profile) ||
            !x86_core_soft_test_cpu_vm86_delivery_bad_gate_access(profile, 0x0eu) ||
            !x86_core_soft_test_cpu_vm86_delivery_bad_gate_access(profile, 0x80u) ||
            !x86_core_soft_test_cpu_vm86_delivery_invalid_tss(profile) || !x86_core_soft_test_cpu_vm86_delivery_bad_tss(profile, 0) ||
            !x86_core_soft_test_cpu_vm86_delivery_bad_tss(profile, 1) || !x86_core_soft_test_cpu_vm86_delivery_invalid_ss0(profile) ||
            !x86_core_soft_test_cpu_vm86_delivery_bad_ss0(profile, 0x0013u, 0x92u, X86_CORE_SOFT_TEST_CPU_VM86_STACK_TOP) ||
            !x86_core_soft_test_cpu_vm86_delivery_bad_ss0(profile, 0x0010u, 0x12u, X86_CORE_SOFT_TEST_CPU_VM86_STACK_TOP) ||
            !x86_core_soft_test_cpu_vm86_delivery_bad_ss0(profile, 0x0010u, 0x90u, X86_CORE_SOFT_TEST_CPU_VM86_STACK_TOP) ||
            !x86_core_soft_test_cpu_vm86_delivery_short_stack(profile)) {
            lib_c_printf("VM86-DELIVERY-CPU:profile=%u:FAILED\n", profile);
            return 1;
        }
    }
    lib_c_printf("VM86-FULL-ROLLBACK:OK\n");
    return 0;
}
