#include "lib/types/memory_interface.h"
#include "support/cpu_instruction_fixture.h"
#include "lib/types/file_interface.h"

/* REAL_UD_TERMINAL_CPU_OWNER: terminal-UD assertions stay CPU-owned. */
static lib_i32 x86_core_soft_test_cpu_fs_gs_test_real(x86_core_base_cpu_profile profile)
{
    static const lib_u8 opcodes[] = { 0xa0u, 0xa1u, 0xa8u, 0xa9u };
    lib_u8 opcode;
    lib_u8 size;
    for (opcode = 0u; opcode != sizeof(opcodes); ++opcode) {
    for (size = 0u; size != 2u; ++size) {
        x86_core_soft_test_cpu_support_instruction_fixture state;

        x86_core_soft_cpu_registers after;
        lib_status status;
        lib_u8 code[] = { 0x0fu, opcodes[opcode], 0u };
        lib_u32 image = 0u;
        lib_u32 before_esp = 0x8000u;
        lib_u16 selector = opcode < 2u ? 0x1234u : 0x5678u;
        lib_i32 pop = (opcodes[opcode] & 1u) != 0u;
        lib_i32 failed = 0;
        x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);
        if (!failed && size) {
            code[0] = 0x66u;
            code[1] = 0x0fu;
            code[2] = opcodes[opcode];
        }
        if (!failed) {
            state.cpu.data.esp = before_esp;
            state.cpu.data.eax = 0x11223344u;
            state.cpu.data.ecx = 0x55667788u;
            state.cpu.data.eflags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF;
            state.cpu.data.fs.selector = 0x1111u;
            state.cpu.data.gs.selector = 0x2222u;
            if (!pop && opcode < 2u) state.cpu.data.fs.selector = selector;
            if (!pop && opcode >= 2u) state.cpu.data.gs.selector = selector;
            if (pop)
                failed |= x86_core_soft_test_cpu_support_instruction_write(&state, before_esp, &selector, 2u, X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) != LIB_STATUS_OK;
            status = x86_core_soft_test_cpu_support_instruction_run(&state, code, size ? 3u : 2u, &after);
            failed |= status != LIB_STATUS_OK || state.fault.valid ||
                after.data.eip != (size ? 3u : 2u) || after.data.eflags != (X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF) ||
                after.data.eax != 0x11223344u || after.data.ecx != 0x55667788u ||
                after.data.esp != (pop ? before_esp + (size ? 4u : 2u) :
                before_esp - (size ? 4u : 2u));
            if (!pop)
                failed |= x86_core_soft_test_cpu_support_instruction_read(&state, after.data.ss.base + after.data.esp, &image, size ? 4u : 2u, X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, LIB_FALSE, LIB_FALSE, 0u) != LIB_STATUS_OK ||
                    (size ? image != (lib_u32)selector : (image & 0xffffu) != selector);
            else if (opcode < 2u) failed |= after.data.fs.selector != selector;
            else failed |= after.data.gs.selector != selector;
        }

        if (failed) return 0;
    }
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_fs_gs_test_80286_reject(void)
{
    static const lib_u8 opcodes[] = { 0xa0u, 0xa1u, 0xa8u, 0xa9u };
    lib_u8 opcode;
    lib_u8 size;

    for (opcode = 0u; opcode != sizeof(opcodes); ++opcode) {
        for (size = 0u; size != 2u; ++size) {
            x86_core_soft_test_cpu_support_instruction_fixture state;

            lib_u8 code[] = { 0x0fu, opcodes[opcode], 0u };
            lib_i32 failed = 0;
            x86_core_soft_test_cpu_support_instruction_prepare(&state, X86_CORE_BASE_CPU_PROFILE_80286);

            if (!failed && size) {
                code[0] = 0x66u;
                code[1] = 0x0fu;
                code[2] = opcodes[opcode];
            }
            if (!failed) {
                state.cpu.data.esp = 0x8000u;
                state.cpu.data.fs.selector = 0x1234u;
                state.cpu.data.gs.selector = 0x5678u;
                state.cpu.data.eflags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF;
                failed |= !x86_core_soft_test_cpu_support_instruction_expect_real_fault(&state, code, size ? 3u : 2u, 6u);
            }

            if (failed)
                return 0;
        }
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_fs_gs_prepare_protected(x86_core_soft_test_cpu_support_instruction_fixture *state,
    x86_core_base_cpu_profile profile)
{
    static const lib_u8 pointer[] = { 0x1fu,0,0,0x03u,0,0 };
    static const lib_u8 gdt[] = {
        0,0,0,0,0,0,0,0, 0xffu,0xffu,0,0x20u,0,0x9au,0,0,
        0xffu,0xffu,0,0,0,0x92u,0,0, 0xffu,0xffu,0,0x40u,0,0x92u,0,0
    };
    static const lib_u8 bootstrap[] = {
        0x0fu,0x01u,0x16u,0x00u,0x01u,0xb8u,0x01u,0x00u,0x0fu,0x01u,0xf0u,
        0xb8u,0x10u,0x00u,0x8eu,0xd8u,0x8eu,0xc0u,0xb8u,0x18u,0x00u,0x8eu,
        0xd0u,0xbcu,0x00u,0x80u,0xeau,0x00u,0x00u,0x08u,0x00u
    };
    x86_core_soft_test_cpu_support_instruction_prepare(state, profile);
    lib_memory_copy(state->memory + 0x100u, pointer, sizeof(pointer));
    lib_memory_copy(state->memory + 0x300u, gdt, sizeof(gdt));
    lib_memory_copy(state->memory, bootstrap, sizeof(bootstrap));
    for (lib_u8 step = 0u; step != 10u; ++step) {
        x86_core_soft_cpu_execution_refresh(&state->execution);
        if (state->execution.stop_requested || state->fault.valid) return 0;
    }
    return state->cpu.data.cs.selector == 8u && state->cpu.data.eip == 0u;
}

static lib_i32 x86_core_soft_test_cpu_fs_gs_test_protected_pop(x86_core_base_cpu_profile profile)
{
    static const lib_u8 opcodes[] = { 0xa1u, 0xa9u };
    lib_u8 opcode;
    for (opcode = 0u; opcode != sizeof(opcodes); ++opcode) {
        x86_core_soft_test_cpu_support_instruction_fixture state;

        x86_core_soft_cpu_registers after;
        lib_u16 selector = 0x0010u;
        lib_i32 failed = !x86_core_soft_test_cpu_fs_gs_prepare_protected(&state, profile);
        if (!failed) {
            state.cpu.data.fs.selector = 0x1111u;
            state.cpu.data.gs.selector = 0x2222u;
            failed |= x86_core_soft_test_cpu_support_instruction_write(&state, 0xc000u, &selector, 2u, X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) != LIB_STATUS_OK ||
                x86_core_soft_test_cpu_support_instruction_write(&state, 0x2000u, (lib_u8[]){0x0fu,opcodes[opcode]}, 2u, X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) != LIB_STATUS_OK;
            state.cpu.data.eip = 0u;
            x86_core_soft_cpu_execution_refresh(&state.execution);
            failed |= state.execution.stop_requested;
            after = state.cpu;
            failed |= after.data.eip != 2u || after.data.esp != 0x00008002u ||
                (opcode == 0u ? after.data.fs.selector : after.data.gs.selector) != selector;
        }

        if (failed) return 0;
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_fs_gs_test_pop_stack_fault(x86_core_base_cpu_profile profile)
{
    static const lib_u8 opcodes[] = { 0xa1u, 0xa9u };
    lib_u8 opcode;
    for (opcode = 0u; opcode != sizeof(opcodes); ++opcode) {
        x86_core_soft_test_cpu_support_instruction_fixture state;
        x86_core_soft_cpu_registers after;
        lib_u16 before_selector;
        lib_u32 before_flags;
        lib_i32 failed = !x86_core_soft_test_cpu_fs_gs_prepare_protected(&state, profile);
        if (!failed) {
            state.cpu.data.ss.limit = 0x7fffu;
            state.cpu.data.esp = 0x8000u;
            state.cpu.data.fs.selector = 0x1111u;
            state.cpu.data.gs.selector = 0x2222u;
            state.cpu.data.eflags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF;
            before_selector = opcode == 0u ? state.cpu.data.fs.selector :
                state.cpu.data.gs.selector;
            before_flags = state.cpu.data.eflags;
            failed |= x86_core_soft_test_cpu_support_instruction_write(&state, 0x2000u, (lib_u8[]){0x0fu,opcodes[opcode]}, 2u, X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) != LIB_STATUS_OK;
            state.cpu.data.eip = 0u;
            x86_core_soft_cpu_execution_refresh(&state.execution);
            failed |= !x86_core_soft_cpu_is_shutdown(&state.execution) || state.execution.stop_requested;
            after = state.cpu;
            failed |= state.fault.valid || !state.delivered_exception.valid ||
                state.delivered_exception.exception_mask != X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN ||
                after.data.eip != 0u || after.data.esp != 0x8000u ||
                after.data.eflags != before_flags ||
                (opcode == 0u ? after.data.fs.selector : after.data.gs.selector) !=
                    before_selector;
        }

        if (failed) return 0;
    }
    return 1;
}

lib_i32 main(void)
{
    const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_80386, X86_CORE_BASE_CPU_PROFILE_80486SX
    };

    if (!x86_core_soft_test_cpu_fs_gs_test_80286_reject()) { lib_c_printf("FS-GS stage=reject\n"); return 1; }
    for (lib_size profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]); ++profile) {
        if (!x86_core_soft_test_cpu_fs_gs_test_real(profiles[profile])) { lib_c_printf("FS-GS stage=real\n"); return 1; }
        if (!x86_core_soft_test_cpu_fs_gs_test_protected_pop(profiles[profile])) { lib_c_printf("FS-GS stage=protected\n"); return 1; }
        if (!x86_core_soft_test_cpu_fs_gs_test_pop_stack_fault(profiles[profile])) return 1;
    }
    lib_c_printf("CPU-FS-GS-STACK:OK\n");
    return 0;
}
