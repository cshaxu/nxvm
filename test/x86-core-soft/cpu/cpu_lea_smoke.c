#include "lib/types/memory_interface.h"
#include "support/cpu_instruction_fixture.h"
#include "lib/types/file_interface.h"

/* REAL_UD_TERMINAL_CPU_OWNER: CPU-local IDTR excludes vector 6,
 * preserving the original no-handler terminal-fault cases. */
static void x86_core_soft_test_cpu_lea_run_prepared(x86_core_soft_test_cpu_support_instruction_fixture *state, const lib_u8 *code,
    lib_u8 bytes, x86_core_soft_cpu_registers *after)
{
    lib_memory_copy(state->memory, code, bytes);
    x86_core_soft_cpu_execution_refresh(&state->execution);
    *after = state->cpu;
}

static void x86_core_soft_test_cpu_lea_set_registers(x86_core_soft_test_cpu_support_instruction_fixture *state)
{
    state->cpu.data.eax = 0xaabb0000u;
    state->cpu.data.ebx = 0x11112000u;
    state->cpu.data.esi = 0x12345000u;
    state->cpu.data.ebp = 0x56780000u;
    state->cpu.data.eflags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF;
}

static lib_i32 x86_core_soft_test_cpu_lea_test_real_forms(void)
{
    static const lib_u8 code16[] = { 0x8du, 0x40u, 0x10u };
    static const lib_u8 code66[] = { 0x66u, 0x8du, 0x40u, 0x10u };
    static const lib_u8 code67[] = { 0x67u, 0x8du, 0x46u, 0x10u };
    static const lib_u8 code6766[] = {
        0x67u, 0x66u, 0x8du, 0x46u, 0x10u
    };
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086,
        X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286,
        X86_CORE_BASE_CPU_PROFILE_80386,
        X86_CORE_BASE_CPU_PROFILE_80486SX
    };
    const lib_u8 *codes[] = { code16, code66, code67, code6766 };
    const lib_u8 code_bytes[] = { 3u, 4u, 4u, 5u };
    const lib_u32 expected_eax[] = {
        0xaabb7010u, 0x00007010u, 0xaabb5010u, 0x12345010u
    };
    lib_u8 profile;
    lib_u8 form;

    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]);
            ++profile) {
        for (form = 0u; form != sizeof(codes) / sizeof(codes[0]); ++form) {
            x86_core_soft_test_cpu_support_instruction_fixture state;
            x86_core_soft_cpu_registers before = {0};
            x86_core_soft_cpu_registers after = {0};
            lib_i32 failed = 0;

            x86_core_soft_test_cpu_support_instruction_prepare(&state, profiles[profile]);

            x86_core_soft_test_cpu_lea_set_registers(&state);
            if (profiles[profile] < X86_CORE_BASE_CPU_PROFILE_80386 && form != 0u)
                state.cpu.data.idtr.limit = 0x17u;
            before = state.cpu;
            if (profiles[profile] == X86_CORE_BASE_CPU_PROFILE_80186 && form != 0u) {
                if (!x86_core_soft_test_cpu_support_instruction_expect_real_fault(&state, codes[form],
                        code_bytes[form], 6u)) return 0;
                continue;
            }
            x86_core_soft_test_cpu_lea_run_prepared(&state, codes[form], code_bytes[form], &after);
            if (profiles[profile] == X86_CORE_BASE_CPU_PROFILE_80286 && form != 0u) {
                if (!x86_core_soft_cpu_is_shutdown(&state.execution) ||
                    state.execution.stop_requested || state.fault.valid ||
                    !state.delivered_exception.valid ||
                    state.delivered_exception.exception_mask != X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN ||
                    after.data.eip != before.data.eip || after.data.eax != before.data.eax ||
                    after.data.eflags != before.data.eflags) return 0;
                continue;
            }
            if (profiles[profile] >= X86_CORE_BASE_CPU_PROFILE_80386 || form == 0u) {
                failed |= state.execution.stop_requested ||
                    state.fault.valid ||
                    after.data.eip != code_bytes[form] ||
                    after.data.eax != expected_eax[form] ||
                    after.data.ebx != before.data.ebx ||
                    after.data.esi != before.data.esi ||
                    after.data.eflags != before.data.eflags;
            }
            else {
                failed |= !state.execution.stop_requested ||
                    !state.fault.valid ||
                    !(state.fault.exception_mask & X86_CORE_BASE_VCPUINS_EXCEPT_UD) ||
                    after.data.eip != before.data.eip ||
                    after.data.eax != before.data.eax ||
                    after.data.eflags != before.data.eflags;
            }
            if (failed)
                return 0;
        }
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_lea_test_register_direct(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086,
        X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286,
        X86_CORE_BASE_CPU_PROFILE_80386,
        X86_CORE_BASE_CPU_PROFILE_80486SX
    };
    static const lib_u8 code[] = { 0x8du, 0xc0u };
    lib_u8 profile;

    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]);
            ++profile) {
        x86_core_soft_test_cpu_support_instruction_fixture state;
        x86_core_soft_cpu_registers before;
        x86_core_soft_cpu_registers after;
        lib_i32 failed = 0;

        x86_core_soft_test_cpu_support_instruction_prepare(&state, profiles[profile]);
        x86_core_soft_test_cpu_lea_set_registers(&state);
        state.cpu.data.idtr.limit = 0x17u;
        before = state.cpu;
        if (profiles[profile] == X86_CORE_BASE_CPU_PROFILE_80186) {
            if (!x86_core_soft_test_cpu_support_instruction_expect_real_fault(&state, code, sizeof(code), 6u)) return 0;
            continue;
        }
        x86_core_soft_test_cpu_lea_run_prepared(&state, code, sizeof(code), &after);
        if (profiles[profile] >= X86_CORE_BASE_CPU_PROFILE_80286) {
            if (!x86_core_soft_cpu_is_shutdown(&state.execution) ||
                state.execution.stop_requested || state.fault.valid ||
                !state.delivered_exception.valid ||
                state.delivered_exception.exception_mask != X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN ||
                after.data.eip != before.data.eip || after.data.eax != before.data.eax ||
                after.data.eflags != before.data.eflags) {
                return 0;
            }
            continue;
        }
        failed |= !state.execution.stop_requested ||
            !state.fault.valid || !(state.fault.exception_mask & X86_CORE_BASE_VCPUINS_EXCEPT_UD) ||
            after.data.eip != before.data.eip ||
            after.data.eax != before.data.eax ||
            after.data.eflags != before.data.eflags;
        if (failed)
            return 0;
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_lea_test_lock_ud(x86_core_base_cpu_profile profile)
{
    static const lib_u8 code[] = { 0xf0u, 0x8du, 0x40u, 0x10u };
    x86_core_soft_test_cpu_support_instruction_fixture state;
    x86_core_soft_cpu_registers before;
    x86_core_soft_cpu_registers after;
    lib_i32 failed = 0;

    x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);

    x86_core_soft_test_cpu_lea_set_registers(&state);
    state.cpu.data.idtr.limit = 0x17u;
    before = state.cpu;
    x86_core_soft_test_cpu_lea_run_prepared(&state, code, sizeof(code), &after);
    failed |= !x86_core_soft_cpu_is_shutdown(&state.execution) ||
        state.execution.stop_requested || state.fault.valid ||
        !state.delivered_exception.valid ||
        state.delivered_exception.exception_mask != X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN ||
        after.data.eip != before.data.eip || after.data.eax != before.data.eax ||
        after.data.eflags != before.data.eflags;
    return !failed;
}

static lib_i32 x86_core_soft_test_cpu_lea_prepare_protected(x86_core_soft_test_cpu_support_instruction_fixture *state,
    x86_core_base_cpu_profile profile)
{
    static const lib_u8 pointer[] = { 0x1fu, 0, 0, 0x03u, 0, 0 };
    static const lib_u8 gdt[] = {
        0, 0, 0, 0, 0, 0, 0, 0, 0xffu, 0xffu, 0, 0x20u, 0, 0x9au, 0, 0,
        0xffu, 0xffu, 0, 0, 0, 0x92u, 0, 0, 0xffu, 0xffu, 0, 0x40u, 0, 0x92u,
        0, 0
    };
    static const lib_u8 bootstrap[] = {
        0x0fu, 0x01u, 0x16u, 0x00u, 0x01u, 0xb8u, 0x01u, 0x00u, 0x0fu, 0x01u,
        0xf0u, 0xb8u, 0x10u, 0x00u, 0x8eu, 0xd8u, 0x8eu, 0xc0u, 0xb8u, 0x18u,
        0x00u, 0x8eu, 0xd0u, 0xbcu, 0x00u, 0x80u, 0xeau, 0x00u, 0x00u, 0x08u,
        0x00u
    };
    static const lib_u8 hlt[] = { 0xf4u };
    x86_core_soft_test_cpu_support_instruction_prepare(state, profile);
    lib_memory_copy(state->memory + 0x0100u, pointer, sizeof(pointer));
    lib_memory_copy(state->memory + 0x0300u, gdt, sizeof(gdt));
    lib_memory_copy(state->memory, bootstrap, sizeof(bootstrap));
    lib_memory_copy(state->memory + 0x2000u, hlt, sizeof(hlt));
    for (lib_u32 step = 0u; step < 96u; ++step) {
        x86_core_soft_cpu_execution_refresh(&state->execution);
        if (state->execution.stop_requested) return 0;
        if (state->cpu.data.flagHalt) return 1;
    }
    return 0;
}

static lib_i32 x86_core_soft_test_cpu_lea_test_protected(x86_core_base_cpu_profile profile)
{
    static const lib_u8 code16[] = { 0x8du, 0x40u, 0x10u };
    static const lib_u8 code66[] = { 0x66u, 0x8du, 0x40u, 0x10u };
    static const lib_u8 code67[] = { 0x67u, 0x8du, 0x46u, 0x10u };
    static const lib_u8 code6766[] = {
        0x67u, 0x66u, 0x8du, 0x46u, 0x10u
    };
    const lib_u8 *codes[] = { code16, code66, code67, code6766 };
    const lib_u8 code_bytes[] = { 3u, 4u, 4u, 5u };
    const lib_u32 expected_eax[] = {
        0xaabb7010u, 0x00007010u, 0xaabb5010u, 0x12345010u
    };
    lib_u8 form;

    for (form = 0u; form != sizeof(codes) / sizeof(codes[0]); ++form) {
        x86_core_soft_test_cpu_support_instruction_fixture state;
        x86_core_soft_cpu_registers before;
        x86_core_soft_cpu_registers after;
        lib_i32 failed = !x86_core_soft_test_cpu_lea_prepare_protected(&state, profile);

        if (!failed) {
            x86_core_soft_test_cpu_lea_set_registers(&state);
            lib_memory_copy(state.memory + 0x2000u, codes[form], code_bytes[form]);
            state.cpu.data.eip = 0u;
            state.cpu.data.flagHalt = LIB_FALSE;
            x86_core_soft_cpu_execution_invalidate_prefetch(&state.execution);
            before = state.cpu;
            x86_core_soft_cpu_execution_refresh(&state.execution);
            failed |= state.execution.stop_requested || state.instructions.data.except != 0u;
            after = state.cpu;
            failed |= after.data.eip != code_bytes[form] ||
                after.data.eax != expected_eax[form] ||
                after.data.ebx != before.data.ebx ||
                after.data.esi != before.data.esi ||
                after.data.eflags != before.data.eflags;
        }
        if (failed)
            return 0;
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_lea_test_null_ds_no_read(x86_core_base_cpu_profile profile)
{
    static const lib_u8 code[] = { 0x8du, 0x40u, 0x10u };
    x86_core_soft_test_cpu_support_instruction_fixture state;
    x86_core_soft_cpu_registers before;
    x86_core_soft_cpu_registers after;
    lib_i32 failed = !x86_core_soft_test_cpu_lea_prepare_protected(&state, profile);

    if (!failed) {
        x86_core_soft_test_cpu_lea_set_registers(&state);
        state.cpu.data.ds.selector = 0u;
        state.cpu.data.ds.flagValid = LIB_FALSE;
        lib_memory_copy(state.memory + 0x2000u, code, sizeof(code));
        state.cpu.data.eip = 0u;
        state.cpu.data.flagHalt = LIB_FALSE;
        x86_core_soft_cpu_execution_invalidate_prefetch(&state.execution);
        before = state.cpu;
        x86_core_soft_cpu_execution_refresh(&state.execution);
        failed |= state.execution.stop_requested || state.instructions.data.except != 0u;
        after = state.cpu;
        failed |= after.data.eip != sizeof(code) ||
            after.data.eax != 0xaabb7010u ||
            after.data.ebx != before.data.ebx ||
            after.data.esi != before.data.esi ||
            after.data.eflags != before.data.eflags ||
            after.data.ds.selector != 0u || after.data.ds.flagValid;
    }
    return !failed;
}

lib_i32 main(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_80386, X86_CORE_BASE_CPU_PROFILE_80486SX
    };

    if (!x86_core_soft_test_cpu_lea_test_real_forms()) { lib_c_printf("lea real\n"); return 1; }
    if (!x86_core_soft_test_cpu_lea_test_register_direct()) { lib_c_printf("lea register\n"); return 1; }
    for (lib_size index = 0u; index < sizeof(profiles) / sizeof(profiles[0]);
        ++index) {
        if (!x86_core_soft_test_cpu_lea_test_lock_ud(profiles[index])) { lib_c_printf("lea lock\n"); return 1; }
        if (!x86_core_soft_test_cpu_lea_test_protected(profiles[index])) { lib_c_printf("lea protected\n"); return 1; }
        if (!x86_core_soft_test_cpu_lea_test_null_ds_no_read(profiles[index])) { lib_c_printf("lea null\n"); return 1; }
    }
    lib_c_printf("LEA-CPU:OK\n");
    return 0;
}
