#ifndef X86_CORE_SOFT_TEST_CPU_SUPPORT_INSTRUCTION_FIXTURE_H
#define X86_CORE_SOFT_TEST_CPU_SUPPORT_INSTRUCTION_FIXTURE_H

#include "lib/types/memory_interface.h"
#include "x86-core-soft/cpu/cpu.h"
#include "x86-core-soft/cpu/cpu_instructions.h"

/* CPU-owned instruction tests: real storage, no PC board or address aliases. */
typedef struct x86_core_soft_test_cpu_support_instruction_fixture {
    x86_core_soft_cpu_registers cpu;
    x86_core_soft_cpu_instruction instructions;
    x86_core_base_machine_cpu_execution_context execution;
    x86_core_base_cpu_fault_snapshot fault;
    x86_core_base_cpu_fault_snapshot delivered_exception;
    lib_u32 writes;
    lib_u8 memory[524288];
} x86_core_soft_test_cpu_support_instruction_fixture;

static inline lib_u32 x86_core_soft_test_cpu_support_instruction_fixture_prefixes(
    const x86_core_base_machine_cpu_execution_context *context)
{
    return context != LIB_NULL && context->instructions != LIB_NULL ?
        x86_core_soft_cpu_instruction_prefix_count(context, &context->instructions->data) : 0u;
}

static inline lib_status x86_core_soft_test_cpu_support_instruction_memory_write(x86_core_soft_test_cpu_support_instruction_fixture *state,
    lib_u32 address, const void *data, lib_size bytes)
{
    if (address > sizeof(state->memory) ||
        bytes > sizeof(state->memory) - address) return LIB_STATUS_IO_ERROR;
    lib_memory_copy(state->memory + address, data, bytes);
    return LIB_STATUS_OK;
}

static inline lib_status x86_core_soft_test_cpu_support_instruction_memory_read(x86_core_soft_test_cpu_support_instruction_fixture *state,
    lib_u32 address, void *data, lib_size bytes)
{
    if (address > sizeof(state->memory) ||
        bytes > sizeof(state->memory) - address) return LIB_STATUS_IO_ERROR;
    lib_memory_copy(data, state->memory + address, bytes);
    return LIB_STATUS_OK;
}

static lib_status x86_core_soft_test_cpu_support_instruction_read(void *opaque, lib_u32 address,
    void *destination, lib_u8 bytes,
    x86_core_base_cpu_memory_access_provenance provenance,
    lib_bool observe_only, lib_bool reset_fetch, lib_u8 cache_control)
{
    (void)cache_control;
    x86_core_soft_test_cpu_support_instruction_fixture *fixture = (x86_core_soft_test_cpu_support_instruction_fixture *)opaque;

    (void)provenance;
    (void)observe_only;
    (void)reset_fetch;
    return x86_core_soft_test_cpu_support_instruction_memory_read(fixture, address, destination, bytes);
}

static lib_status x86_core_soft_test_cpu_support_instruction_write(void *opaque, lib_u32 address,
    const void *source, lib_u8 bytes,
    x86_core_base_cpu_memory_access_provenance provenance, lib_u8 cache_control)
{
    (void)cache_control;
    x86_core_soft_test_cpu_support_instruction_fixture *fixture = (x86_core_soft_test_cpu_support_instruction_fixture *)opaque;

    (void)provenance;
    const lib_status status = x86_core_soft_test_cpu_support_instruction_memory_write(fixture, address, source, bytes);
    if (status == LIB_STATUS_OK) ++fixture->writes;
    return status;
}

static lib_bool x86_core_soft_test_cpu_support_instruction_interrupt_pending(void *opaque)
{
    (void)opaque;
    return LIB_FALSE;
}

/* This isolated instruction bus has no external wait controller. */
static inline lib_status x86_core_soft_test_cpu_support_instruction_special_cycle(void *opaque,
    x86_core_base_cpu_special_cycle cycle, lib_bool *acknowledged)
{
    (void)opaque;
    (void)cycle;
    *acknowledged = LIB_TRUE;
    return LIB_STATUS_OK;
}

static inline void x86_core_soft_test_cpu_support_instruction_cancel_special_cycle(void *opaque,
    x86_core_base_cpu_special_cycle cycle)
{
    (void)opaque;
    (void)cycle;
}

static const x86_core_soft_cpu_bus_provider x86_core_soft_test_cpu_support_instruction_bus = {
    .read_memory = x86_core_soft_test_cpu_support_instruction_read,
    .write_memory = x86_core_soft_test_cpu_support_instruction_write,
    .interrupt_pending = x86_core_soft_test_cpu_support_instruction_interrupt_pending,
    .special_cycle = x86_core_soft_test_cpu_support_instruction_special_cycle,
    .cancel_special_cycle = x86_core_soft_test_cpu_support_instruction_cancel_special_cycle
};

static void x86_core_soft_test_cpu_support_instruction_fault(void *opaque,
    const x86_core_base_cpu_fault_snapshot *fault)
{
    ((x86_core_soft_test_cpu_support_instruction_fixture *)opaque)->fault = *fault;
}

static void x86_core_soft_test_cpu_support_instruction_delivered_exception(void *opaque,
    const x86_core_base_cpu_fault_snapshot *snapshot)
{
    ((x86_core_soft_test_cpu_support_instruction_fixture *)opaque)->delivered_exception = *snapshot;
}

static const x86_core_soft_cpu_execution_diagnostic_provider x86_core_soft_test_cpu_support_instruction_diagnostics = {
    .record_delivered_exception = x86_core_soft_test_cpu_support_instruction_delivered_exception,
    .record_fault = x86_core_soft_test_cpu_support_instruction_fault
};

static void x86_core_soft_test_cpu_support_instruction_prepare_with_bus(x86_core_soft_test_cpu_support_instruction_fixture *fixture,
    x86_core_base_cpu_profile profile,
    const x86_core_soft_cpu_bus_provider *bus, void *bus_context)
{
    const x86_core_base_cpu_instruction_timing timing = { .base_ticks = 1u };

    lib_memory_set(fixture, 0, sizeof(*fixture));
    x86_core_soft_cpu_execution_context_initialize(&fixture->execution,
        &fixture->cpu, &fixture->instructions, bus, bus_context);
    x86_core_soft_cpu_execution_context_bind_profiles(&fixture->execution,
        profile, X86_CORE_BASE_FPU_PROFILE_NONE, LIB_FALSE,
        X86_CORE_BASE_CPU_PROTECTED_DATA_RELOAD_STRICT, &timing);
    x86_core_soft_cpu_state_initialize(&fixture->execution);
    x86_core_soft_cpu_state_reset(&fixture->execution);
    x86_core_soft_cpu_execution_context_bind_diagnostic_provider(
        &fixture->execution, &x86_core_soft_test_cpu_support_instruction_diagnostics, fixture);
    x86_core_soft_cpu_execution_load_segment(&fixture->execution,
        &fixture->cpu.data.cs, 0u);
    x86_core_soft_cpu_execution_load_segment(&fixture->execution,
        &fixture->cpu.data.ds, 0u);
    x86_core_soft_cpu_execution_load_segment(&fixture->execution,
        &fixture->cpu.data.es, 0u);
    x86_core_soft_cpu_execution_load_segment(&fixture->execution,
        &fixture->cpu.data.ss, 0u);
    fixture->cpu.data.eip = 0u;
}

static inline void x86_core_soft_test_cpu_support_instruction_prepare(x86_core_soft_test_cpu_support_instruction_fixture *fixture,
    x86_core_base_cpu_profile profile)
{
    x86_core_soft_test_cpu_support_instruction_prepare_with_bus(fixture, profile,
        &x86_core_soft_test_cpu_support_instruction_bus, fixture);
}

static inline lib_status x86_core_soft_test_cpu_support_instruction_run(x86_core_soft_test_cpu_support_instruction_fixture *fixture,
    const lib_u8 *code, lib_u8 bytes, x86_core_soft_cpu_registers *after)
{
    lib_memory_copy(fixture->memory, code, bytes);
    x86_core_soft_cpu_execution_refresh(&fixture->execution);
    *after = fixture->cpu;
    return fixture->execution.stop_requested ? LIB_STATUS_INTERNAL_ERROR : LIB_STATUS_OK;
}

static inline lib_bool x86_core_soft_test_cpu_support_instruction_segments_same(const x86_core_soft_cpu_registers *before,
    const x86_core_soft_cpu_registers *after)
{
    return lib_memory_compare(&before->data.es, &after->data.es,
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

/* Real guest bootstrap shared by protected stack instruction scenarios. */
static inline lib_bool x86_core_soft_test_cpu_support_instruction_boot_protected(x86_core_soft_test_cpu_support_instruction_fixture *state)
{
    static const lib_u8 pointer[] = {0x1fu, 0u, 0u, 0x03u, 0u, 0u};
    static const lib_u8 gdt[] = {
        0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u,
        0xffu, 0xffu, 0u, 0x20u, 0u, 0x9au, 0u, 0u,
        0xffu, 0xffu, 0u, 0x30u, 0u, 0x92u, 0u, 0u,
        0xffu, 0xffu, 0u, 0x40u, 0u, 0x92u, 0u, 0u
    };
    static const lib_u8 bootstrap[] = {
        0x0fu, 0x01u, 0x16u, 0x00u, 0x01u, 0xb8u, 0x01u, 0x00u,
        0x0fu, 0x01u, 0xf0u, 0xb8u, 0x10u, 0x00u, 0x8eu, 0xd8u,
        0x8eu, 0xc0u, 0xb8u, 0x18u, 0x00u, 0x8eu, 0xd0u, 0xbcu,
        0x00u, 0x80u, 0xeau, 0x00u, 0x00u, 0x08u, 0x00u
    };
    lib_u8 instruction;

    if (x86_core_soft_test_cpu_support_instruction_write(state, 0x0100u, pointer, sizeof(pointer),
            X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) != LIB_STATUS_OK ||
        x86_core_soft_test_cpu_support_instruction_write(state, 0x0300u, gdt, sizeof(gdt),
            X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) != LIB_STATUS_OK ||
        x86_core_soft_test_cpu_support_instruction_write(state, 0u, bootstrap, sizeof(bootstrap),
            X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) != LIB_STATUS_OK)
        return LIB_FALSE;
    for (instruction = 0u; instruction != 10u; ++instruction) {
        x86_core_soft_cpu_execution_refresh(&state->execution);
        if (state->execution.stop_requested || state->fault.valid) return LIB_FALSE;
    }
    return state->cpu.data.cs.selector == 8u && state->cpu.data.eip == 0u;
}

/* Configure a real protected GP handler, including the VM86 ring-zero stack.
 * The caller retains its selected CPU and bus; this adds no simulated fault. */
static inline void x86_core_soft_test_cpu_support_instruction_prepare_protected_exception(
    x86_core_soft_test_cpu_support_instruction_fixture *fixture, lib_u8 mode)
{
    const lib_bool vm86 = mode == 4u;
    const lib_u8 cpl = vm86 ? 3u : mode;
    const lib_u8 target_cpl = vm86 ? 0u : cpl;
    const lib_u8 descriptor[] = {0xffu, 0xffu, 0u, 0u, 0u,
        (lib_u8)(0x9bu | (target_cpl << 5u)), 0u, 0u};
    const lib_u8 stack[] = {0xffu, 0xffu, 0u, 0u, 0u, 0x93u, 0u, 0u};
    const lib_u8 gate[] = {0u, 3u, (lib_u8)(8u | target_cpl), 0u, 0u, 0x8eu, 0u, 0u};

    fixture->cpu.data.cr0 = X86_CORE_BASE_VCPU_CR0_PE;
    fixture->cpu.data.cs.selector = (lib_u16)(8u | cpl);
    fixture->cpu.data.cs.dpl = cpl;
    fixture->cpu.data.ss.selector = (lib_u16)(0x10u | cpl);
    fixture->cpu.data.ss.dpl = cpl;
    fixture->cpu.data.esp = 0x800u;
    fixture->cpu.data.eflags = 2u | (vm86 ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_VM : 0u);
    fixture->cpu.data.gdtr = (x86_core_soft_cpu_data_sreg){.flagValid = LIB_TRUE,
        .sregtype = X86_CORE_SOFT_CPU_SREG_GDTR, .base = 0x200u, .limit = 23u};
    fixture->cpu.data.idtr = (x86_core_soft_cpu_data_sreg){.flagValid = LIB_TRUE,
        .sregtype = X86_CORE_SOFT_CPU_SREG_IDTR, .base = 0x400u, .limit = 0x87u};
    lib_memory_copy(fixture->memory + 0x208u, descriptor, sizeof(descriptor));
    lib_memory_copy(fixture->memory + 0x210u, stack, sizeof(stack));
    lib_memory_copy(fixture->memory + 0x468u, gate, sizeof(gate));
    if (vm86) {
        const lib_u32 ring0_sp = 0x1000u;
        const lib_u16 ring0_ss = 0x10u;
        fixture->cpu.data.tr = (x86_core_soft_cpu_data_sreg){.flagValid = LIB_TRUE,
            .sregtype = X86_CORE_SOFT_CPU_SREG_TR, .selector = 0x18u, .base = 0x600u, .limit = 0x67u};
        fixture->cpu.data.tr.sys.type = 0xbu;
        lib_memory_copy(fixture->memory + 0x604u, &ring0_sp, sizeof(ring0_sp));
        lib_memory_copy(fixture->memory + 0x608u, &ring0_ss, sizeof(ring0_ss));
    }
}

/* Real UD/GP proofs use valid handlers; early strict diagnostics do not invent
 * hardware exceptions. Missing tables are separate shutdown tests. */
static inline lib_bool x86_core_soft_test_cpu_support_instruction_expect_real_fault(x86_core_soft_test_cpu_support_instruction_fixture *state,
    const lib_u8 *code, lib_u8 bytes, lib_u8 id)
{
    x86_core_soft_cpu_registers before, after;
    const lib_u16 vector[] = {0x0100u, 0u};
    lib_u16 frame[3] = {0};
    const x86_core_base_cpu_profile profile = state->execution.cpu_profile;
    const lib_u32 exception = 1u << id;
    const lib_u32 writes = state->writes;

    before = state->cpu;
    if (profile < X86_CORE_BASE_CPU_PROFILE_80186)
        return x86_core_soft_test_cpu_support_instruction_run(state, code, bytes, &after) == LIB_STATUS_INTERNAL_ERROR &&
            state->fault.valid && state->fault.exception_mask == exception &&
            state->writes == writes &&
            lib_memory_compare(&before, &after, sizeof(before)) == 0;
    lib_memory_copy(state->memory + id * 4u, vector, sizeof(vector));
    if (x86_core_soft_test_cpu_support_instruction_run(state, code, bytes, &after) != LIB_STATUS_OK ||
        state->fault.valid || !state->delivered_exception.valid ||
        state->writes != writes + 3u ||
        state->delivered_exception.exception_mask != exception ||
        state->delivered_exception.exception_code != 0u ||
        state->delivered_exception.point.eip != before.data.eip ||
        state->delivered_exception.point.cs != before.data.cs.selector ||
        state->delivered_exception.eflags != before.data.eflags)
        return LIB_FALSE;
    lib_memory_copy(frame, state->memory + after.data.ss.base + (lib_u16)after.data.esp,
        sizeof(frame));
    if (frame[0] != before.data.ip || frame[1] != before.data.cs.selector ||
        frame[2] != (lib_u16)(before.data.flags | 2u |
            (profile < X86_CORE_BASE_CPU_PROFILE_80286 ? 0xf000u : 0u)))
        return LIB_FALSE;
    before.data.eip = 0x0100u;
    before.data.cs.flagValid = LIB_TRUE;
    before.data.cs.selector = 0u;
    before.data.cs.base = 0u;
    before.data.cs.limit = 0xffffu;
    before.data.cs.dpl = 0u;
    before.data.cs.accessed = LIB_TRUE;
    before.data.cs.seg.executable = LIB_TRUE;
    before.data.cs.seg.exec.defsize = LIB_FALSE;
    before.data.cs.seg.exec.conform = LIB_FALSE;
    before.data.cs.seg.exec.readable = LIB_TRUE;
    before.data.sp = (lib_u16)(before.data.sp - 6u);
    before.data.eflags &= ~(X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_TF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF);
    return lib_memory_compare(&before, &after, sizeof(before)) == 0;
}

static inline lib_u32 *x86_core_soft_test_cpu_support_instruction_gpr(x86_core_soft_cpu_registers *cpu, lib_u8 index)
{
    switch (index) {
    case 0: return &cpu->data.eax;
    case 1: return &cpu->data.ecx;
    case 2: return &cpu->data.edx;
    case 3: return &cpu->data.ebx;
    case 4: return &cpu->data.esp;
    case 5: return &cpu->data.ebp;
    case 6: return &cpu->data.esi;
    default: return &cpu->data.edi;
    }
}

static inline lib_u32 x86_core_soft_test_cpu_support_instruction_operand(
    x86_core_soft_cpu_registers *cpu, lib_u8 index, lib_u8 width)
{
    const lib_u8 reg = width == 1u ? index & 3u : index;
    const lib_u8 shift = width == 1u && index >= 4u ? 8u : 0u;
    const lib_u32 mask = width == 1u ? 0xffu : width == 2u ? 0xffffu : LIB_UINT32_MAX;

    return (*x86_core_soft_test_cpu_support_instruction_gpr(cpu, reg) >> shift) & mask;
}

static inline void x86_core_soft_test_cpu_support_instruction_set_operand(
    x86_core_soft_cpu_registers *cpu, lib_u8 index, lib_u8 width, lib_u32 value)
{
    const lib_u8 reg = width == 1u ? index & 3u : index;
    const lib_u8 shift = width == 1u && index >= 4u ? 8u : 0u;
    const lib_u32 mask = width == 1u ? 0xffu : width == 2u ? 0xffffu : LIB_UINT32_MAX;
    lib_u32 *target = x86_core_soft_test_cpu_support_instruction_gpr(cpu, reg);

    *target = (*target & ~(mask << shift)) | ((value & mask) << shift);
}

static inline void x86_core_soft_test_cpu_support_instruction_enter_protected(x86_core_soft_test_cpu_support_instruction_fixture *fixture,
    lib_u8 cpl, lib_bool vm86)
{
    x86_core_soft_cpu_registers *cpu = &fixture->cpu;

    cpu->data.cr0 |= X86_CORE_BASE_VCPU_CR0_PE;
    cpu->data.cs.selector = (lib_u16)(0x0008u | cpl);
    cpu->data.cs.base = 0u;
    cpu->data.cs.limit = 0xffffu;
    cpu->data.cs.dpl = cpl;
    cpu->data.cs.flagValid = LIB_TRUE;
    cpu->data.cs.sregtype = X86_CORE_SOFT_CPU_SREG_CODE;
    cpu->data.cs.seg.executable = LIB_TRUE;
    if (vm86) {
        cpu->data.eflags |= X86_CORE_SOFT_CPU_VCPU_EFLAGS_VM;
        cpu->data.cs.dpl = 3u;
    }
}

static inline lib_bool x86_core_soft_test_cpu_support_instruction_gprs_flags_same(const x86_core_soft_cpu_registers *before, const x86_core_soft_cpu_registers *after)
{
    return before->data.eax == after->data.eax &&
        before->data.ecx == after->data.ecx &&
        before->data.edx == after->data.edx &&
        before->data.ebx == after->data.ebx &&
        before->data.esp == after->data.esp &&
        before->data.ebp == after->data.ebp &&
        before->data.esi == after->data.esi &&
        before->data.edi == after->data.edi &&
        before->data.eflags == after->data.eflags;
}

static inline lib_bool x86_core_soft_test_cpu_support_instruction_run_from_zero(x86_core_soft_test_cpu_support_instruction_fixture *state,
    const lib_u8 *code, lib_u8 bytes, x86_core_soft_cpu_registers *after)
{
    state->cpu.data.eip = 0u;
    return x86_core_soft_test_cpu_support_instruction_run(state, code, bytes, after) == LIB_STATUS_OK &&
        !state->fault.valid;
}

static inline lib_bool x86_core_soft_test_cpu_support_instruction_run_steps(x86_core_soft_test_cpu_support_instruction_fixture *state, const lib_u8 *code,
    lib_u8 bytes, lib_u8 steps, x86_core_soft_cpu_registers *after)
{
    lib_memory_copy(state->memory, code, bytes);
    state->cpu.data.eip = 0u;
    for (lib_u8 step = 0u; step < steps; ++step) {
        x86_core_soft_cpu_execution_refresh(&state->execution);
        if (state->execution.stop_requested || state->fault.valid) return LIB_FALSE;
    }
    *after = state->cpu;
    return LIB_TRUE;
}

static inline lib_bool x86_core_soft_test_cpu_support_instruction_expect_ud(x86_core_base_cpu_profile profile,
    const lib_u8 *code, lib_u8 bytes)
{
    x86_core_soft_test_cpu_support_instruction_fixture state;
    x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);
    return x86_core_soft_test_cpu_support_instruction_expect_real_fault(&state, code, bytes, 6u);
}

static inline lib_u32 x86_core_soft_test_cpu_support_instruction_parity_flag(lib_u32 value)
{
    lib_u8 bits = 0u;
    value &= 0xffu;
    while (value) { bits ^= (lib_u8)(value & 1u); value >>= 1u; }
    return bits ? 0u : X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF;
}

static inline void x86_core_soft_test_cpu_support_instruction_seed_stack(x86_core_soft_test_cpu_support_instruction_fixture *state)
{
    x86_core_soft_cpu_registers *cpu = &state->cpu;

    cpu->data.eax = 0xa1a23344u;
    cpu->data.ecx = 0xb1b25566u;
    cpu->data.edx = 0xc1c27788u;
    cpu->data.ebx = 0xd1d299aau;
    cpu->data.esp = 0x12348000u;
    cpu->data.ebp = 0xe1e2bbcdu;
    cpu->data.esi = 0xf1f2ddefu;
    cpu->data.edi = 0x1122a5a5u;
    cpu->data.eflags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF |
        X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF;
}

static inline lib_bool x86_core_soft_test_cpu_support_instruction_inc_dec_run(x86_core_soft_test_cpu_support_instruction_fixture *state, const lib_u8 *code,
    lib_size bytes, lib_bool fault, x86_core_soft_cpu_registers *out_registers,
    x86_core_base_cpu_diagnostic *diagnostic)
{
    lib_status status;

    if (fault) state->cpu.data.idtr.limit = 0x17u;
    status = x86_core_soft_test_cpu_support_instruction_run(state, code, (lib_u8)bytes, out_registers);
    *diagnostic = (x86_core_base_cpu_diagnostic){0};
    diagnostic->first_fault = state->fault;
    return status == (fault ? LIB_STATUS_INTERNAL_ERROR : LIB_STATUS_OK);
}

static inline lib_bool x86_core_soft_test_cpu_support_instruction_gprs_except_eax_same(const x86_core_soft_cpu_registers *before,
    const x86_core_soft_cpu_registers *after)
{
    return after->data.ecx == before->data.ecx &&
        after->data.edx == before->data.edx &&
        after->data.ebx == before->data.ebx &&
        after->data.esp == before->data.esp &&
        after->data.ebp == before->data.ebp &&
        after->data.esi == before->data.esi &&
        after->data.edi == before->data.edi;
}

static inline lib_bool x86_core_soft_test_cpu_support_instruction_gprs_except_esp_same(const x86_core_soft_cpu_registers *before,
    const x86_core_soft_cpu_registers *after)
{
    return before->data.eax == after->data.eax &&
        before->data.ecx == after->data.ecx &&
        before->data.edx == after->data.edx &&
        before->data.ebx == after->data.ebx &&
        before->data.ebp == after->data.ebp &&
        before->data.esi == after->data.esi &&
        before->data.edi == after->data.edi;
}

static inline lib_bool x86_core_soft_test_cpu_support_instruction_run_to_end(x86_core_soft_test_cpu_support_instruction_fixture *state,
    const lib_u8 *code, lib_u8 bytes, x86_core_soft_cpu_registers *after)
{
    return x86_core_soft_test_cpu_support_instruction_run(state, code, bytes, after) == LIB_STATUS_OK &&
        !state->fault.valid && after->data.eip == bytes;
}

static inline lib_status x86_core_soft_test_cpu_support_instruction_read_data(x86_core_soft_test_cpu_support_instruction_fixture *state, lib_u32 address,
    void *bytes, lib_size byte_count)
{
    if (byte_count > 255u) return LIB_STATUS_INVALID_ARGUMENT;
    return x86_core_soft_test_cpu_support_instruction_read(state, address, bytes,
        (lib_u8)byte_count, X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA,
        LIB_FALSE, LIB_FALSE, 0u);
}

static inline void x86_core_soft_test_cpu_support_instruction_set_interrupt_gate(lib_u8 *idt, lib_u8 vector, lib_u16 offset)
{
    const lib_u16 index = (lib_u16)vector * 8u;

    idt[index] = (lib_u8)offset;
    idt[index + 1u] = (lib_u8)(offset >> 8u);
    idt[index + 2u] = 0x08u;
    idt[index + 5u] = 0x86u;
}

static inline lib_bool x86_core_soft_test_cpu_support_instruction_protected_step(x86_core_soft_test_cpu_support_instruction_fixture *fixture,
    const lib_u8 *code, lib_u8 bytes, x86_core_soft_cpu_registers *after)
{
    fixture->cpu.data.eip = 0u;
    lib_memory_copy(fixture->memory + fixture->cpu.data.cs.base, code, bytes);
    x86_core_soft_cpu_execution_refresh(&fixture->execution);
    *after = fixture->cpu;
    return !fixture->execution.stop_requested && !fixture->fault.valid;
}

#endif
