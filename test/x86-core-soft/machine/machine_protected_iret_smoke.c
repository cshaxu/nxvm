#include "lib/types/scalar_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/file_interface.h"

#include "x86-core-base/machine/debug_interface.h"
#include "debug_fixture.h"

#define X86_CORE_SOFT_TEST_MACHINE_IRET_GDT_BASE 0x0300u
#define X86_CORE_SOFT_TEST_MACHINE_IRET_CODE_BASE 0x2000u
#define X86_CORE_SOFT_TEST_MACHINE_IRET_STACK 0x8000u
#define X86_CORE_SOFT_TEST_MACHINE_IRET_CODE_ACCESS (X86_CORE_SOFT_TEST_MACHINE_IRET_GDT_BASE + 13u)

typedef enum x86_core_soft_test_machine_iret_negative {
    X86_CORE_SOFT_TEST_MACHINE_IRET_NEGATIVE_NONE,
    X86_CORE_SOFT_TEST_MACHINE_IRET_NEGATIVE_NONPRESENT,
    X86_CORE_SOFT_TEST_MACHINE_IRET_NEGATIVE_LIMIT,
    X86_CORE_SOFT_TEST_MACHINE_IRET_NEGATIVE_CODE_TYPE,
    X86_CORE_SOFT_TEST_MACHINE_IRET_NEGATIVE_CODE_DPL,
    X86_CORE_SOFT_TEST_MACHINE_IRET_NEGATIVE_STACK_LIMIT
} x86_core_soft_test_machine_iret_negative;

typedef struct x86_core_soft_test_machine_iret_machine {
    x86_core_base_machine_context *machine;
} x86_core_soft_test_machine_iret_machine;

static lib_i32 x86_core_soft_test_machine_iret_write(x86_core_soft_test_machine_iret_machine *state, lib_u32 address,
    const void *data, lib_size bytes)
{
    return state != LIB_NULL && state->machine != LIB_NULL &&
        x86_core_base_machine_memory_write(state->machine, address, data, bytes) ==
            LIB_STATUS_OK;
}

static lib_i32 x86_core_soft_test_machine_iret_prepare(x86_core_soft_test_machine_iret_machine *state, x86_core_soft_test_machine_iret_negative negative,
    lib_i32 small_stack, lib_i32 conforming, lib_i32 user_cpl)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE
    };
    lib_u8 gdt[] = {
        0,0,0,0,0,0,0,0,
        0xffu,0xffu,0,0x20u,0,0x9au,0x40u,0,
        0xffu,0xffu,0,0,0,0x92u,0xcfu,0
    };
    static const lib_u8 pointers[] = {0x17u,0,0,3,0,0};
    static const lib_u8 setup[] = {
        0x0fu,0x01u,0x16u,0,1, 0xb8u,1,0,0x0fu,0x01u,0xf0u,
        0xb8u,0x10u,0,0x8eu,0xd8u,0x8eu,0xc0u,0xbcu,0,0,
        0x8eu,0xd0u,0xeau,0,4,8,0
    };
    const x86_core_base_cpu_debug_register_patch entry = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_SS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP),
        .values = {[X86_CORE_BASE_CPU_DEBUG_EIP] = 0x700u}
    };
    x86_core_base_machine_run_result result;

    if (state == LIB_NULL) return 0;
    lib_memory_set(state, 0, sizeof(*state));
    if (small_stack) gdt[22u] = 0x8fu;
    if (negative == X86_CORE_SOFT_TEST_MACHINE_IRET_NEGATIVE_STACK_LIMIT) {
        gdt[16u] = 1u; gdt[17u] = 0u; gdt[22u] = 0x40u;
    }
    if (x86_core_base_machine_neutral_create(&config, &state->machine) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(state->machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(state->machine) != LIB_STATUS_OK ||
        x86_core_base_machine_debug_patch_registers(state->machine, &entry) != LIB_STATUS_OK ||
        !x86_core_soft_test_machine_iret_write(state, X86_CORE_SOFT_TEST_MACHINE_IRET_GDT_BASE, gdt, sizeof(gdt)) ||
        !x86_core_soft_test_machine_iret_write(state, 0x100u, pointers, sizeof(pointers)) ||
        !x86_core_soft_test_machine_iret_write(state, 0x700u, setup, sizeof(setup)) ||
        x86_core_base_machine_run(state->machine, (x86_core_base_machine_run_budget){9u,0u}, &result) != LIB_STATUS_OK ||
        result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET || result.executed != 9u) return 0;
    if (negative == X86_CORE_SOFT_TEST_MACHINE_IRET_NEGATIVE_NONPRESENT) gdt[13u] &= 0x7fu;
    if (conforming) gdt[13u] = 0x9eu;
    if (negative == X86_CORE_SOFT_TEST_MACHINE_IRET_NEGATIVE_CODE_TYPE) gdt[13u] = 0x92u;
    if (negative == X86_CORE_SOFT_TEST_MACHINE_IRET_NEGATIVE_CODE_DPL) gdt[13u] = 0xbau;
    if (negative == X86_CORE_SOFT_TEST_MACHINE_IRET_NEGATIVE_LIMIT) { gdt[8u] = 0u; gdt[9u] = 0u; }
    if (user_cpl) { gdt[13u] = 0xfau; gdt[21u] = 0xf2u; }
    if (!x86_core_soft_test_machine_iret_write(state, X86_CORE_SOFT_TEST_MACHINE_IRET_GDT_BASE, gdt, sizeof(gdt))) return 0;
    x86_core_soft_test_machine_fixture_write_register(state->machine, X86_CORE_BASE_CPU_DEBUG_ESP,
        user_cpl ? 0x9000u : small_stack ? 0x18000u : X86_CORE_SOFT_TEST_MACHINE_IRET_STACK);
    if (user_cpl) {
        static const lib_u8 transfer = 0xcfu;
        const lib_u32 frame[] = {0u,0x0bu,2u,X86_CORE_SOFT_TEST_MACHINE_IRET_STACK,0x13u};
        if (!x86_core_soft_test_machine_iret_write(state, 0x2400u, &transfer, sizeof(transfer)) ||
            !x86_core_soft_test_machine_iret_write(state, 0x9000u, frame, sizeof(frame)) ||
            x86_core_base_machine_run(state->machine, (x86_core_base_machine_run_budget){1u,0u}, &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET || result.executed != 1u) return 0;
    } else {
        x86_core_soft_test_machine_fixture_write_register(state->machine, X86_CORE_BASE_CPU_DEBUG_EIP, 0u);
    }
    x86_core_soft_test_machine_fixture_write_register(state->machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS,
        user_cpl ? 2u : 0x202u);
    const x86_core_base_cpu_debug_cpu_snapshot snapshot = x86_core_soft_test_machine_fixture_capture_cpu(state->machine);
    return snapshot.cs.selector == (user_cpl ? 0x0bu : 8u) &&
        snapshot.cs.base == X86_CORE_SOFT_TEST_MACHINE_IRET_CODE_BASE && snapshot.cs.defsize &&
        snapshot.ss.selector == (user_cpl ? 0x13u : 0x10u) &&
        snapshot.esp == (small_stack ? 0x18000u : X86_CORE_SOFT_TEST_MACHINE_IRET_STACK) &&
        snapshot.eip == 0u;
}

static lib_i32 x86_core_soft_test_machine_iret_run(x86_core_soft_test_machine_iret_machine *state, lib_i32 expect_shutdown,
    x86_core_base_cpu_debug_cpu_snapshot *after,
    x86_core_base_cpu_diagnostic *diagnostic)
{
    const x86_core_base_machine_run_budget budget = {16u, 0u};
    x86_core_base_machine_run_result result;
    lib_status status = x86_core_base_machine_run(state->machine, budget, &result);

    if (x86_core_base_machine_get_cpu_diagnostic(state->machine, diagnostic) !=
        LIB_STATUS_OK) return 0;
    *after = x86_core_soft_test_machine_fixture_capture_cpu(state->machine);
    return expect_shutdown ? status == LIB_STATUS_OK &&
        result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT &&
        result.detail == X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN : status == LIB_STATUS_OK &&
        result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT;
}

static lib_i32 x86_core_soft_test_machine_iret_test_success(lib_u8 prefix, lib_i32 operand16,
    lib_i32 small_stack, lib_i32 conforming)
{
    x86_core_soft_test_machine_iret_machine state;
    x86_core_base_cpu_diagnostic diagnostic;
    x86_core_base_cpu_debug_cpu_snapshot after;
    lib_u8 code[] = { prefix, 0xcfu, 0xf4u };
    lib_u32 frame32[] = { prefix ? 2u : 1u, 0x0008u, 0x00000203u };
    lib_u16 frame16[] = { 2u, 0x0008u, 0x0203u };
    lib_u32 expected_esp = small_stack ?
        (operand16 ? 0x00018006u : 0x0001800cu) :
        (operand16 ? X86_CORE_SOFT_TEST_MACHINE_IRET_STACK + 6u : X86_CORE_SOFT_TEST_MACHINE_IRET_STACK + 12u);
    lib_i32 failed = !x86_core_soft_test_machine_iret_prepare(&state, X86_CORE_SOFT_TEST_MACHINE_IRET_NEGATIVE_NONE, small_stack,
        conforming, 0);

    if (!failed) {
        failed |= !x86_core_soft_test_machine_iret_write(&state, X86_CORE_SOFT_TEST_MACHINE_IRET_CODE_BASE, prefix ? code : code + 1u,
                prefix ? sizeof(code) : sizeof(code) - 1u) ||
            !x86_core_soft_test_machine_iret_write(&state, X86_CORE_SOFT_TEST_MACHINE_IRET_STACK, operand16 ? (const void *)frame16 :
                (const void *)frame32, operand16 ? sizeof(frame16) : sizeof(frame32)) ||
            !x86_core_soft_test_machine_iret_run(&state, 0, &after, &diagnostic) || diagnostic.first_fault.valid ||
            after.eip != (prefix ? 3u : 2u) || after.esp != expected_esp ||
            after.cs.selector != 0x0008u || after.eflags != 0x00000203u;
    }
    x86_core_base_machine_destroy(state.machine);
    return !failed;
}

static lib_i32 x86_core_soft_test_machine_iret_test_failure(x86_core_soft_test_machine_iret_negative negative)
{
    x86_core_soft_test_machine_iret_machine state;
    x86_core_base_cpu_diagnostic diagnostic;
    x86_core_base_cpu_debug_cpu_snapshot before;
    x86_core_base_cpu_debug_cpu_snapshot after;
    lib_u8 program[] = {0xcfu,0xf4u};
    lib_u32 frame[] = { negative == X86_CORE_SOFT_TEST_MACHINE_IRET_NEGATIVE_LIMIT ? 1u : 1u,
        0x0008u, 0x00000203u };
    lib_u8 access_before = 0u;
    lib_u8 access_after = 0u;
    lib_i32 failed = !x86_core_soft_test_machine_iret_prepare(&state, negative, 0, 0, 0);

    if (!failed) {
        before = x86_core_soft_test_machine_fixture_capture_cpu(state.machine);
        failed |= !x86_core_soft_test_machine_iret_write(&state, X86_CORE_SOFT_TEST_MACHINE_IRET_CODE_BASE, program, sizeof(program)) ||
            !x86_core_soft_test_machine_iret_write(&state, X86_CORE_SOFT_TEST_MACHINE_IRET_STACK, frame, sizeof(frame)) ||
            x86_core_base_machine_memory_inspect(state.machine,
                X86_CORE_SOFT_TEST_MACHINE_IRET_CODE_ACCESS, (void *)lib_pointer_to_uptr(&(access_before)), 1u) != LIB_STATUS_OK ||
            !x86_core_soft_test_machine_iret_run(&state, 1, &after, &diagnostic) ||
            diagnostic.first_fault.valid || !diagnostic.last_delivered_exception.valid ||
            !(((diagnostic.last_delivered_exception.exception_mask) & (X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN)) != 0u) ||
            x86_core_base_machine_memory_inspect(state.machine,
                X86_CORE_SOFT_TEST_MACHINE_IRET_CODE_ACCESS, (void *)lib_pointer_to_uptr(&(access_after)), 1u) != LIB_STATUS_OK ||
            after.eip != before.eip || after.esp != before.esp ||
            after.eflags != before.eflags ||
            lib_memory_compare(&after.cs, &before.cs, sizeof(before.cs)) != 0 ||
            lib_memory_compare(&after.ss, &before.ss, sizeof(before.ss)) != 0 ||
            access_after != access_before;
    }
    x86_core_base_machine_destroy(state.machine);
    return !failed;
}

static lib_i32 x86_core_soft_test_machine_iret_test_user_flags(void)
{
    const x86_core_base_machine_run_budget budget = {1u, 0u};
    x86_core_base_machine_run_result result;
    x86_core_base_cpu_diagnostic diagnostic;
    x86_core_soft_test_machine_iret_machine state;
    x86_core_base_cpu_debug_cpu_snapshot after;
    lib_u8 program[] = {0xcfu,0x90u};
    lib_u32 frame[] = {1u,0x000bu,0x00013203u};
    lib_i32 failed = !x86_core_soft_test_machine_iret_prepare(&state, X86_CORE_SOFT_TEST_MACHINE_IRET_NEGATIVE_NONE, 0, 0, 1);

    if (!failed) {
        failed |= !x86_core_soft_test_machine_iret_write(&state, X86_CORE_SOFT_TEST_MACHINE_IRET_CODE_BASE, program, sizeof(program)) ||
            !x86_core_soft_test_machine_iret_write(&state, X86_CORE_SOFT_TEST_MACHINE_IRET_STACK, frame, sizeof(frame)) ||
            x86_core_base_machine_run(state.machine, budget, &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
            x86_core_base_machine_get_cpu_diagnostic(state.machine, &diagnostic) != LIB_STATUS_OK;
        after = x86_core_soft_test_machine_fixture_capture_cpu(state.machine);
        if (!failed) failed |= diagnostic.first_fault.valid || after.eip != 1u ||
            after.esp != X86_CORE_SOFT_TEST_MACHINE_IRET_STACK + 12u || after.cs.selector != 0x000bu ||
            after.eflags != 0x00010003u;
    }
    x86_core_base_machine_destroy(state.machine);
    return !failed;
}

lib_i32 main(void)
{
    if (!x86_core_soft_test_machine_iret_test_success(0u, 0, 0, 0) || !x86_core_soft_test_machine_iret_test_success(0x66u, 1, 0, 0) ||
        !x86_core_soft_test_machine_iret_test_success(0x67u, 0, 0, 0) || !x86_core_soft_test_machine_iret_test_success(0x66u, 1, 1, 0) ||
        !x86_core_soft_test_machine_iret_test_success(0u, 0, 0, 1) ||
        !x86_core_soft_test_machine_iret_test_user_flags() ||
        !x86_core_soft_test_machine_iret_test_failure(X86_CORE_SOFT_TEST_MACHINE_IRET_NEGATIVE_NONPRESENT) ||
        !x86_core_soft_test_machine_iret_test_failure(X86_CORE_SOFT_TEST_MACHINE_IRET_NEGATIVE_LIMIT) ||
        !x86_core_soft_test_machine_iret_test_failure(X86_CORE_SOFT_TEST_MACHINE_IRET_NEGATIVE_CODE_TYPE) ||
        !x86_core_soft_test_machine_iret_test_failure(X86_CORE_SOFT_TEST_MACHINE_IRET_NEGATIVE_CODE_DPL) ||
        !x86_core_soft_test_machine_iret_test_failure(X86_CORE_SOFT_TEST_MACHINE_IRET_NEGATIVE_STACK_LIMIT)) return 1;
    lib_c_printf("SAME-CPL-IRET:OK\n");
    lib_c_printf("PROTECTED-IRET:OK\n");
    return 0;
}
