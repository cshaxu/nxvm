#include "lib/types/memory_interface.h"
#include "lib/types/file_interface.h"

#include "x86-core-base/machine/debug_interface.h"
#include "debug_fixture.h"

#define X86_CORE_SOFT_TEST_MACHINE_VM86_IRET_CODE 0x0100u
#define X86_CORE_SOFT_TEST_MACHINE_VM86_IRET_STACK 0x8000u
#define X86_CORE_SOFT_TEST_MACHINE_VM86_IRET_PAGE_DIRECTORY 0xa000u
#define X86_CORE_SOFT_TEST_MACHINE_VM86_IRET_PAGE_TABLE 0xb000u
#define X86_CORE_SOFT_TEST_MACHINE_VM86_IRET_PAGE_FLAGS 0x00000007u

typedef struct x86_core_soft_test_machine_vm86_iret_state { x86_core_base_machine_context *machine; } x86_core_soft_test_machine_vm86_iret_state;

static lib_i32 x86_core_soft_test_machine_vm86_iret_prepare(x86_core_soft_test_machine_vm86_iret_state *state,
    const lib_u8 *instruction, lib_u8 bytes,
    lib_u32 stack_limit)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 0x100000u,
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE
    };
    const lib_u32 frame[9u] = {
        0x00000010u, 0xa5a50200u, X86_CORE_BASE_CPU_DEBUG_EFLAGS_VM | X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF,
        0x00001234u, 0xb6b60300u, 0xc7c70500u, 0xd8d80400u,
        0xe9e90600u, 0xfafa0700u
    };
    lib_u8 gdt[] = {
        0,0,0,0,0,0,0,0,
        0xffu,0xffu,0,1,0,0x9au,0x40u,0,
        0xffu,0xffu,0,0,0,0x92u,0x40u,0
    };
    static const lib_u8 pointer[] = {0x17u,0,0,3,0,0};
    static const lib_u8 setup[] = {
        0x0fu,0x01u,0x16u,0,1, 0xb8u,1,0, 0x0fu,0x01u,0xf0u,
        0xb8u,0x10u,0, 0x8eu,0xd8u,0x8eu,0xc0u,0x8eu,0xd0u,
        0xbcu,0,0x80u, 0xeau,0,4,8,0
    };
    const x86_core_base_cpu_debug_register_patch real_entry = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_SS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP),
        .values = {[X86_CORE_BASE_CPU_DEBUG_EIP] = 0x700u}
    };
    x86_core_base_machine_run_result result;

    lib_memory_set(state, 0, sizeof(*state));
    gdt[16u] = (lib_u8)stack_limit;
    gdt[17u] = (lib_u8)(stack_limit >> 8u);
    if (x86_core_base_machine_neutral_create(&config, &state->machine) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(state->machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(state->machine) != LIB_STATUS_OK ||
        x86_core_base_machine_debug_patch_registers(state->machine, &real_entry) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(state->machine, 0x300u, gdt, sizeof(gdt)) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(state->machine, 0x100u, pointer, sizeof(pointer)) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(state->machine, 0x700u, setup, sizeof(setup)) != LIB_STATUS_OK ||
        x86_core_base_machine_run(state->machine, (x86_core_base_machine_run_budget){9u,0u}, &result) != LIB_STATUS_OK ||
        result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET || result.executed != 9u ||
        x86_core_base_machine_memory_write(state->machine, X86_CORE_SOFT_TEST_MACHINE_VM86_IRET_CODE, instruction, bytes) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(state->machine, 0x2010u,
            (const lib_u8[]){0x90u,0xf4u}, 2u) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(state->machine, X86_CORE_SOFT_TEST_MACHINE_VM86_IRET_STACK, frame, sizeof(frame)) != LIB_STATUS_OK)
        return 0;
    x86_core_soft_test_machine_fixture_write_register(state->machine, X86_CORE_BASE_CPU_DEBUG_EIP, 0u);
    x86_core_soft_test_machine_fixture_write_register(state->machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS,
        X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF);
    const x86_core_base_cpu_debug_cpu_snapshot snapshot = x86_core_soft_test_machine_fixture_capture_cpu(state->machine);
    return snapshot.cs.selector == 8u && snapshot.cs.base == X86_CORE_SOFT_TEST_MACHINE_VM86_IRET_CODE &&
        snapshot.cs.defsize && snapshot.ss.selector == 0x10u &&
        snapshot.ss.limit == stack_limit && snapshot.ss.big &&
        snapshot.esp == X86_CORE_SOFT_TEST_MACHINE_VM86_IRET_STACK;
}

static lib_i32 x86_core_soft_test_machine_vm86_iret_cache(const x86_core_base_cpu_debug_segment_snapshot *sreg,
    lib_u16 selector, lib_bool code)
{
    return sreg->selector == selector && sreg->base == (lib_u32)selector << 4u &&
        sreg->limit == 0xffffu && sreg->dpl == 3u && !sreg->accessed &&
        sreg->executable == code && (code ? !sreg->defsize && !sreg->conform &&
            sreg->readable : !sreg->big && !sreg->expdown && sreg->writable);
}
static lib_i32 x86_core_soft_test_machine_vm86_iret_success(const lib_u8 *instruction,
    lib_u8 bytes)
{
    x86_core_soft_test_machine_vm86_iret_state state; x86_core_base_machine_run_result result;
    x86_core_base_cpu_diagnostic diagnostic;
    x86_core_base_cpu_debug_cpu_snapshot after;
    lib_i32 failed = !x86_core_soft_test_machine_vm86_iret_prepare(
        &state, instruction, bytes, 0x0000ffffu);

    if (!failed) {
        failed |= x86_core_base_machine_run(state.machine,
            (x86_core_base_machine_run_budget){ 2u, 0u }, &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
            x86_core_base_machine_get_cpu_diagnostic(state.machine, &diagnostic) != LIB_STATUS_OK ||
            diagnostic.first_fault.valid;
        after = x86_core_soft_test_machine_fixture_capture_cpu(state.machine);
        failed |= after.eflags !=
                (X86_CORE_BASE_CPU_DEBUG_EFLAGS_VM | X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF | 0x02u) ||
            after.eip != 0x0011u ||
            after.esp != 0x00001234u ||
            !x86_core_soft_test_machine_vm86_iret_cache(&after.cs, 0x0200u, LIB_TRUE) ||
            !x86_core_soft_test_machine_vm86_iret_cache(&after.ss, 0x0300u, LIB_FALSE) ||
            !x86_core_soft_test_machine_vm86_iret_cache(&after.es, 0x0500u, LIB_FALSE) ||
            !x86_core_soft_test_machine_vm86_iret_cache(&after.ds, 0x0400u, LIB_FALSE) ||
            !x86_core_soft_test_machine_vm86_iret_cache(&after.fs, 0x0600u, LIB_FALSE) ||
            !x86_core_soft_test_machine_vm86_iret_cache(&after.gs, 0x0700u, LIB_FALSE);
    }
    x86_core_base_machine_destroy(state.machine);
    return !failed;
}

static lib_i32 x86_core_soft_test_machine_vm86_iret_stack_atomic(void)
{
    x86_core_soft_test_machine_vm86_iret_state state; x86_core_base_machine_run_result result; x86_core_base_cpu_debug_cpu_snapshot before, after;
    lib_i32 failed = !x86_core_soft_test_machine_vm86_iret_prepare(&state, (const lib_u8[]){ 0xcfu },
        1u, X86_CORE_SOFT_TEST_MACHINE_VM86_IRET_STACK + 31u);

    if (!failed) {
        before = x86_core_soft_test_machine_fixture_capture_cpu(state.machine);
        (void)x86_core_base_machine_run(state.machine,
            (x86_core_base_machine_run_budget){ 1u, 0u }, &result);
        after = x86_core_soft_test_machine_fixture_capture_cpu(state.machine);
        failed |= lib_memory_compare(&before, &after, sizeof(before)) != 0;
    }
    x86_core_base_machine_destroy(state.machine);
    return !failed;
}

static lib_i32 x86_core_soft_test_machine_vm86_iret_paging_success(void)
{
    x86_core_soft_test_machine_vm86_iret_state state;
    x86_core_base_machine_run_result result;
    x86_core_base_cpu_diagnostic diagnostic;
    x86_core_base_cpu_debug_cpu_snapshot after;
    lib_i32 failed = !x86_core_soft_test_machine_vm86_iret_prepare(&state, (const lib_u8[]){ 0xcfu },
        1u, 0x0000ffffu);

    if (!failed) {
        failed |= !x86_core_soft_test_machine_fixture_write_u32(state.machine, X86_CORE_SOFT_TEST_MACHINE_VM86_IRET_PAGE_DIRECTORY,
                X86_CORE_SOFT_TEST_MACHINE_VM86_IRET_PAGE_TABLE | X86_CORE_SOFT_TEST_MACHINE_VM86_IRET_PAGE_FLAGS) ||
            !x86_core_soft_test_machine_fixture_write_u32(state.machine, X86_CORE_SOFT_TEST_MACHINE_VM86_IRET_PAGE_TABLE,
                X86_CORE_SOFT_TEST_MACHINE_VM86_IRET_PAGE_FLAGS) ||
            !x86_core_soft_test_machine_fixture_write_u32(state.machine, X86_CORE_SOFT_TEST_MACHINE_VM86_IRET_PAGE_TABLE + 2u * 4u,
                0x2000u | X86_CORE_SOFT_TEST_MACHINE_VM86_IRET_PAGE_FLAGS) ||
            !x86_core_soft_test_machine_fixture_write_u32(state.machine, X86_CORE_SOFT_TEST_MACHINE_VM86_IRET_PAGE_TABLE + 8u * 4u,
                0x8000u | X86_CORE_SOFT_TEST_MACHINE_VM86_IRET_PAGE_FLAGS);
        x86_core_soft_test_machine_fixture_write_register(state.machine, X86_CORE_BASE_CPU_DEBUG_CR3, X86_CORE_SOFT_TEST_MACHINE_VM86_IRET_PAGE_DIRECTORY);
        x86_core_soft_test_machine_fixture_write_register(state.machine, X86_CORE_BASE_CPU_DEBUG_CR0,
            x86_core_soft_test_machine_fixture_capture_cpu(state.machine).cr0 | 0x80000000u);
        failed |= x86_core_base_machine_run(state.machine,
                (x86_core_base_machine_run_budget){ 2u, 0u }, &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
            x86_core_base_machine_get_cpu_diagnostic(state.machine, &diagnostic) !=
                LIB_STATUS_OK || diagnostic.first_fault.valid;
        after = x86_core_soft_test_machine_fixture_capture_cpu(state.machine);
        failed |= after.cr3 != X86_CORE_SOFT_TEST_MACHINE_VM86_IRET_PAGE_DIRECTORY ||
            after.eip != 0x0011u ||
            after.esp != 0x00001234u ||
            !(((after.eflags) & (X86_CORE_BASE_CPU_DEBUG_EFLAGS_VM)) != 0u) || !x86_core_soft_test_machine_vm86_iret_cache(
                &after.cs, 0x0200u, LIB_TRUE) ||
            !x86_core_soft_test_machine_vm86_iret_cache(&after.ss, 0x0300u,
                LIB_FALSE);
    }
    x86_core_base_machine_destroy(state.machine);
    return !failed;
}

lib_i32 main(void)
{
    if (!x86_core_soft_test_machine_vm86_iret_success((const lib_u8[]){ 0xcfu }, 1u) ||
        !x86_core_soft_test_machine_vm86_iret_success((const lib_u8[]){ 0x67u, 0xcfu }, 2u) ||
        !x86_core_soft_test_machine_vm86_iret_stack_atomic() || !x86_core_soft_test_machine_vm86_iret_paging_success())
        return 1;
    lib_c_printf("VM86-IRET:OK\n");
    return 0;
}
