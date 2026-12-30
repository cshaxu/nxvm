#include "lib/types/test_interface.h"
#include "lib/types/file_interface.h"
#include "pic_fixture.h"
#include "ibmpc-hardware/board-base/machine_board_state.h"
#include "lib/types/memory_interface.h"
#include "board_board_fixture_interface.h"
#define main cli_sti_main
#include "machine_cli_sti_interrupt_smoke.c"
#include "support/instruction_fixture.h"

#undef main

static lib_i32 ibmpc_hardware_test_board_base_hlt_gprs_preserved(const x86_core_base_cpu_debug_cpu_snapshot *before, const x86_core_base_cpu_debug_cpu_snapshot *after)
{
    return before->eax == after->eax &&
        before->ecx == after->ecx &&
        before->edx == after->edx &&
        before->ebx == after->ebx &&
        before->esp == after->esp &&
        before->ebp == after->ebp &&
        before->esi == after->esi &&
        before->edi == after->edi;
}

static void ibmpc_hardware_test_board_base_hlt_seed(ibmpc_hardware_test_board_base_cli_sti_machine *state)
{
    const x86_core_base_cpu_debug_register_patch seed = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EAX) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ECX) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EDX) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EBX) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ESP) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EBP) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ESI) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EDI) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EFLAGS),
        .values = {
            [X86_CORE_BASE_CPU_DEBUG_EAX] = 0xaabbccddu,
            [X86_CORE_BASE_CPU_DEBUG_ECX] = 0x11223344u,
            [X86_CORE_BASE_CPU_DEBUG_EDX] = 0x55667788u,
            [X86_CORE_BASE_CPU_DEBUG_EBX] = 0x99aabbccu,
            [X86_CORE_BASE_CPU_DEBUG_ESP] = 0x00008000u,
            [X86_CORE_BASE_CPU_DEBUG_EBP] = 0x00000120u,
            [X86_CORE_BASE_CPU_DEBUG_ESI] = 0x00000010u,
            [X86_CORE_BASE_CPU_DEBUG_EDI] = 0x00000020u,
            [X86_CORE_BASE_CPU_DEBUG_EFLAGS] = X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF |
                X86_CORE_BASE_CPU_DEBUG_EFLAGS_PF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_AF |
                X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_SF |
                X86_CORE_BASE_CPU_DEBUG_EFLAGS_DF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_OF
        }
    };
    if (x86_core_base_machine_debug_patch_registers(state->machine, &seed) != LIB_STATUS_OK)
        lib_test_assert(LIB_FALSE);
}

static lib_bool ibmpc_hardware_test_board_base_hlt_is_halted(const x86_core_base_machine_context *machine)
{
    x86_core_base_cpu_state state;
    if (x86_core_base_machine_get_cpu_state(machine, &state) != LIB_STATUS_OK)
        lib_test_assert(LIB_FALSE);
    return state.halted != 0u;
}

static lib_i32 ibmpc_hardware_test_board_base_hlt_run(ibmpc_hardware_test_board_base_cli_sti_machine *state, const lib_u8 *code,
    lib_u8 bytes, lib_u32 budget, lib_status *status,
    x86_core_base_machine_run_result *result, x86_core_base_cpu_debug_cpu_snapshot *after,
    x86_core_base_cpu_diagnostic *diagnostic)
{
    if (x86_core_base_machine_memory_write(state->machine, 0u, code, bytes) !=
        LIB_STATUS_OK)
        return 0;
    *status = x86_core_base_machine_run(state->machine,
        (x86_core_base_machine_run_budget){ budget, 0u }, result);
    *after = ibmpc_hardware_test_board_base_composition_capture_cpu(state->machine);
    return x86_core_base_machine_get_cpu_diagnostic(state->machine, diagnostic) ==
        LIB_STATUS_OK;
}

static lib_i32 ibmpc_hardware_test_board_base_hlt_test_defaults(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086,
        X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286,
        X86_CORE_BASE_CPU_PROFILE_80386
    };
    const lib_u8 code[] = { 0xf4u };
    lib_u8 profile;

    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]);
        ++profile) {
        ibmpc_hardware_test_board_base_cli_sti_machine state;
        x86_core_base_cpu_diagnostic diagnostic;
        x86_core_base_machine_run_result result;
        x86_core_base_cpu_debug_cpu_snapshot before = {0};
        x86_core_base_cpu_debug_cpu_snapshot after = {0};
        lib_status status = LIB_STATUS_INVALID_STATE;
        lib_i32 failed = !ibmpc_hardware_test_board_base_cli_sti_prepare(profiles[profile], &state, LIB_FALSE);

        if (!failed) {
            ibmpc_hardware_test_board_base_hlt_seed(&state);
            before = ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine);
            failed = !ibmpc_hardware_test_board_base_hlt_run(&state, code, sizeof(code), 1u, &status,
                &result, &after, &diagnostic);
            failed |= status != LIB_STATUS_OK;
            failed |= result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT;
            failed |= diagnostic.first_fault.valid;
            failed |= after.eip != 1u;
            failed |= !ibmpc_hardware_test_board_base_hlt_is_halted(state.machine);
            failed |= after.eflags != before.eflags;
            failed |= !ibmpc_hardware_test_board_base_hlt_gprs_preserved(&before, &after);
            failed |= !ibmpc_hardware_test_board_base_support_instruction_segments_same(&before, &after);
        }
        x86_core_base_machine_destroy(state.machine);
        if (failed) return 0;
    }
    return 1;
}

static lib_i32 ibmpc_hardware_test_board_base_hlt_test_attributes_and_rejections(void)
{
    static const lib_u8 prefixes[][2] = {
        { 0x66u, 0u },
        { 0x67u, 0u },
        { 0x66u, 0x67u }
    };
    static const x86_core_base_cpu_profile legacy[] = {
        X86_CORE_BASE_CPU_PROFILE_8086,
        X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286
    };
    lib_u8 prefix;

    for (prefix = 0u; prefix != sizeof(prefixes) / sizeof(prefixes[0]);
        ++prefix) {
        ibmpc_hardware_test_board_base_cli_sti_machine state;
        x86_core_base_cpu_diagnostic diagnostic;
        x86_core_base_machine_run_result result;
        x86_core_base_cpu_debug_cpu_snapshot before = {0};
        x86_core_base_cpu_debug_cpu_snapshot after = {0};
        lib_status status = LIB_STATUS_INVALID_STATE;
        lib_u8 code[] = { prefixes[prefix][0], 0xf4u, 0u };
        lib_u8 bytes = prefix == 2u ? 3u : 2u;
        lib_i32 failed = !ibmpc_hardware_test_board_base_cli_sti_prepare(X86_CORE_BASE_CPU_PROFILE_80386, &state, LIB_FALSE);

        if (prefix == 2u) {
            code[1] = prefixes[prefix][1];
            code[2] = 0xf4u;
        }
        if (!failed) {
            ibmpc_hardware_test_board_base_hlt_seed(&state);
            before = ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine);
            failed = !ibmpc_hardware_test_board_base_hlt_run(&state, code, bytes, 1u, &status, &result,
                &after, &diagnostic);
            failed |= status != LIB_STATUS_OK;
            failed |= result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT;
            failed |= diagnostic.first_fault.valid;
            failed |= after.eip != bytes;
            failed |= !ibmpc_hardware_test_board_base_hlt_is_halted(state.machine);
            failed |= after.eflags != before.eflags;
            failed |= !ibmpc_hardware_test_board_base_hlt_gprs_preserved(&before, &after);
            failed |= !ibmpc_hardware_test_board_base_support_instruction_segments_same(&before, &after);
        }
        x86_core_base_machine_destroy(state.machine);
        if (failed) return 0;
    }
    for (prefix = 0u; prefix != sizeof(prefixes) / sizeof(prefixes[0]);
        ++prefix) {
        lib_u8 profile;

        for (profile = 0u; profile != sizeof(legacy) / sizeof(legacy[0]);
            ++profile) {
            ibmpc_hardware_test_board_base_cli_sti_machine state;
            x86_core_base_cpu_diagnostic diagnostic;
            x86_core_base_machine_run_result result;
            x86_core_base_cpu_debug_cpu_snapshot before = {0};
            x86_core_base_cpu_debug_cpu_snapshot after = {0};
            lib_status status = LIB_STATUS_INVALID_STATE;
            lib_u8 code[] = { prefixes[prefix][0], 0xf4u, 0u };
            lib_u8 bytes = prefix == 2u ? 3u : 2u;
            lib_i32 failed = !ibmpc_hardware_test_board_base_cli_sti_prepare(legacy[profile], &state, LIB_TRUE);

            if (prefix == 2u) {
                code[1] = prefixes[prefix][1];
                code[2] = 0xf4u;
            }
            if (!failed) {
                ibmpc_hardware_test_board_base_hlt_seed(&state);
                /* REAL_UD_TERMINAL_IVT_REJECT: installed before freeze. */
                before = ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine);
                failed |= !ibmpc_hardware_test_board_base_hlt_run(&state, code, bytes, 1u, &status,
                    &result, &after, &diagnostic);
                failed |= status != LIB_STATUS_INTERNAL_ERROR;
                failed |= result.reason != X86_CORE_BASE_MACHINE_STOP_FAULT;
                failed |= !diagnostic.first_fault.valid;
                failed |= !(((diagnostic.first_fault.exception_mask) & (legacy[profile] == X86_CORE_BASE_CPU_PROFILE_8086 ?
                        X86_CORE_BASE_VCPUINS_EXCEPT_UD : X86_CORE_BASE_VCPUINS_EXCEPT_CE)) != 0u);
                failed |= lib_memory_compare(&before, &after, sizeof(before)) != 0;
            }
            x86_core_base_machine_destroy(state.machine);
            if (failed) return 0;
        }
    }
    for (prefix = 0u; prefix != 4u; ++prefix) {
        ibmpc_hardware_test_board_base_cli_sti_machine state;
        x86_core_base_cpu_diagnostic diagnostic;
        x86_core_base_machine_run_result result;
        x86_core_base_cpu_debug_cpu_snapshot before = {0};
        x86_core_base_cpu_debug_cpu_snapshot after = {0};
        lib_status status = LIB_STATUS_INVALID_STATE;
        lib_u8 code[] = { 0xf0u, 0xf4u, 0u, 0u };
        lib_u8 bytes = prefix == 0u ? 2u : prefix == 3u ? 4u : 3u;
        lib_i32 failed = !ibmpc_hardware_test_board_base_cli_sti_prepare(X86_CORE_BASE_CPU_PROFILE_80386, &state, LIB_TRUE);

        if (prefix != 0u) {
            code[1] = prefixes[prefix - 1u][0];
            code[2] = 0xf4u;
        }
        if (prefix == 3u) {
            code[2] = prefixes[2][1];
            code[3] = 0xf4u;
        }
        if (!failed) {
            ibmpc_hardware_test_board_base_hlt_seed(&state);
            /* REAL_UD_TERMINAL_IVT_REJECT: installed before freeze. */
            before = ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine);
            failed |= !ibmpc_hardware_test_board_base_hlt_run(&state, code, bytes, 1u, &status, &result,
                &after, &diagnostic);
            failed |= status != LIB_STATUS_INTERNAL_ERROR;
            failed |= result.reason != X86_CORE_BASE_MACHINE_STOP_FAULT;
            failed |= !diagnostic.first_fault.valid;
            failed |= !(((diagnostic.first_fault.exception_mask) & (X86_CORE_BASE_VCPUINS_EXCEPT_CE)) != 0u);
            failed |= lib_memory_compare(&before, &after, sizeof(before)) != 0;
        }
        x86_core_base_machine_destroy(state.machine);
        if (failed) return 0;
    }
    return 1;
}

static lib_i32 ibmpc_hardware_test_board_base_hlt_test_protected(void)
{
    const lib_u8 code[] = { 0xf4u };
    ibmpc_hardware_test_board_base_cli_sti_machine state;
    x86_core_base_cpu_diagnostic diagnostic;
    x86_core_base_machine_run_result result;
    x86_core_base_cpu_debug_cpu_snapshot before = {0};
    x86_core_base_cpu_debug_cpu_snapshot after = {0};
    lib_status status;
    lib_i32 failed = !ibmpc_hardware_test_board_base_cli_sti_prepare_mode(&state, 0u, 2u);

    if (!failed) {
        ibmpc_hardware_test_board_base_hlt_seed(&state);
        before = ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine);
        failed |= x86_core_base_machine_memory_write(state.machine, 0x2000u, code,
            sizeof(code)) != LIB_STATUS_OK;
        status = x86_core_base_machine_run(state.machine,
            (x86_core_base_machine_run_budget){ 1u, 0u }, &result);
        after = ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine);
        failed |= x86_core_base_machine_get_cpu_diagnostic(state.machine, &diagnostic) !=
            LIB_STATUS_OK;
        failed |= status != LIB_STATUS_OK;
        failed |= result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT;
        failed |= diagnostic.first_fault.valid;
        failed |= after.eip != 1u;
        failed |= !ibmpc_hardware_test_board_base_hlt_is_halted(state.machine);
        failed |= after.eflags != before.eflags;
        failed |= !ibmpc_hardware_test_board_base_hlt_gprs_preserved(&before, &after);
        failed |= !ibmpc_hardware_test_board_base_support_instruction_segments_same(&before, &after);
    }
    x86_core_base_machine_destroy(state.machine);
    if (failed)
        return 0;

    failed = !ibmpc_hardware_test_board_base_cli_sti_prepare_mode(&state, 1u, 2u);
    if (!failed) {
        ibmpc_hardware_test_board_base_hlt_seed(&state);
        const lib_u8 absent_gate[8] = {0};
        failed |= x86_core_base_machine_memory_write(state.machine, 0x0400u + 13u * 8u,
            absent_gate, sizeof(absent_gate)) != LIB_STATUS_OK;
        before = ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine);
        failed |= x86_core_base_machine_memory_write(state.machine, 0x2000u, code,
            sizeof(code)) != LIB_STATUS_OK;
        status = x86_core_base_machine_run(state.machine,
            (x86_core_base_machine_run_budget){ 1u, 0u }, &result);
        after = ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine);
        failed |= !ibmpc_hardware_test_board_base_machine_fixture_shutdown_wait(status, &result);
        failed |= lib_memory_compare(&before, &after, sizeof(before)) != 0;
    }
    x86_core_base_machine_destroy(state.machine);
    return !failed;
}

static lib_i32 ibmpc_hardware_test_board_base_hlt_test_vm86(void)
{
    const lib_u8 code[] = { 0xf4u };
    ibmpc_hardware_test_board_base_cli_sti_machine state;
    x86_core_base_cpu_diagnostic diagnostic;
    x86_core_base_machine_run_result result;
    x86_core_base_cpu_debug_cpu_snapshot after = {0};
    lib_status status;
    const lib_u32 flags = X86_CORE_BASE_CPU_DEBUG_EFLAGS_VM | X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF |
        (3u << 12u);
    lib_i32 failed = !ibmpc_hardware_test_board_base_cli_sti_prepare_mode(&state, 2u, flags | 2u);

    if (!failed) {
        failed = x86_core_base_machine_memory_write(state.machine, 0u, code,
            sizeof(code)) != LIB_STATUS_OK;
    }
    if (!failed) {
        ibmpc_hardware_test_board_base_hlt_seed(&state);
        ibmpc_hardware_test_board_base_composition_machine_fixture_write_register(state.machine,
            X86_CORE_BASE_CPU_DEBUG_EFLAGS, flags | 2u);
        status = x86_core_base_machine_run(state.machine,
            (x86_core_base_machine_run_budget){ 1u, 0u }, &result);
        after = ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine);
        failed |= x86_core_base_machine_get_cpu_diagnostic(state.machine, &diagnostic) !=
            LIB_STATUS_OK;
        failed |= status != LIB_STATUS_OK;
        failed |= result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET;
        failed |= diagnostic.first_fault.valid;
        failed |= !diagnostic.last_delivered_exception.valid;
        failed |= !(((diagnostic.last_delivered_exception.exception_mask) & (X86_CORE_BASE_VCPUINS_EXCEPT_GP)) != 0u);
        failed |= after.cs.selector != 0x0008u ||
            after.ss.selector != 0x0010u || after.eip != 0x00000100u ||
            (((after.eflags) & (X86_CORE_BASE_CPU_DEBUG_EFLAGS_VM)) != 0u);
    }
    x86_core_base_machine_destroy(state.machine);
    return !failed;
}

static lib_i32 ibmpc_hardware_test_board_base_hlt_test_irq(void)
{
    static const lib_u8 hlt = 0xf4u;
    const lib_u32 vector = 0x20u;
    const lib_u16 offset = 0x0100u;
    const lib_u16 segment = 0u;
    ibmpc_hardware_test_board_base_cli_sti_machine state;
    ibmpc_hardware_board_base_pic_irq_source *source = LIB_NULL;
    x86_core_base_machine_run_result result;
    x86_core_base_cpu_debug_cpu_snapshot before = {0};
    x86_core_base_cpu_debug_cpu_snapshot after = {0};
    lib_u16 frame_ip = 0u;
    lib_i32 failed = !ibmpc_hardware_test_board_base_cli_sti_prepare(X86_CORE_BASE_CPU_PROFILE_80386, &state, LIB_FALSE);

    if (!failed) {
        failed = !ibmpc_hardware_test_board_base_cli_sti_real_entry(state.machine, 0u);
        failed |= x86_core_base_machine_memory_write(state.machine, vector * 4u,
            &offset, sizeof(offset)) != LIB_STATUS_OK;
        failed |= x86_core_base_machine_memory_write(state.machine, vector * 4u + 2u,
            &segment, sizeof(segment)) != LIB_STATUS_OK;
        failed |= x86_core_base_machine_memory_write(state.machine, offset, &hlt,
            sizeof(hlt)) != LIB_STATUS_OK;
        failed |= x86_core_base_machine_memory_write(state.machine, 0u, &hlt,
            sizeof(hlt)) != LIB_STATUS_OK;
    }
    if (!failed) {
        ibmpc_hardware_test_board_base_hlt_seed(&state);
        ibmpc_hardware_test_board_base_composition_machine_fixture_write_register(state.machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS,
            ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine).eflags | (X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF));
        before = ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine);
        lib_memory_set(&source, 0, sizeof(source));
        ibmpc_hardware_test_board_base_pic_program_vector(state.board->shared_pic_master, (lib_u8)vector);
        ibmpc_hardware_test_board_base_pic_bind_source(&source,
            state.board->shared_pic_master,
            state.board->shared_pic_slave, 0u);
        ibmpc_hardware_board_base_pic_irq_source_assert(source);
        failed = x86_core_base_machine_run(state.machine,
            (x86_core_base_machine_run_budget){ 2u, 0u }, &result) != LIB_STATUS_OK;
        ibmpc_hardware_board_base_pic_irq_source_deassert(source);
        failed |= result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT;
        after = ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine);
        failed |= after.eip != offset + 1u;
        failed |= !ibmpc_hardware_test_board_base_hlt_is_halted(state.machine);
        failed |= after.eflags !=
            (before.eflags & ~X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF);
        failed |= after.eax != before.eax;
        failed |= after.ecx != before.ecx;
        failed |= after.edx != before.edx;
        failed |= after.ebx != before.ebx;
        failed |= after.ebp != before.ebp;
        failed |= after.esi != before.esi;
        failed |= after.edi != before.edi;
        failed |= after.esp != ((before.esp & 0xffff0000u) |
            (lib_u16)(before.esp - 6u));
        failed |= !ibmpc_hardware_test_board_base_support_instruction_segments_same(&before, &after);
        failed |= !(((ibmpc_hardware_test_board_base_pic_read(state.board->shared_pic_master, 0x0bu)) & (IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_ISR_IRQ(0u))) != 0u);
        failed |= (((ibmpc_hardware_test_board_base_pic_read(state.board->shared_pic_master, 0x0au)) & (IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_IRR_IRQ(0u))) != 0u);
        failed |= x86_core_base_machine_memory_read(state.machine,
            after.ss.base + (lib_u16)after.esp,
            (void *)&frame_ip, sizeof(frame_ip)) != LIB_STATUS_OK;
        failed |= frame_ip != 1u;
    }
    x86_core_base_machine_destroy(state.machine);
    if (failed)
        return 0;

    failed = !ibmpc_hardware_test_board_base_cli_sti_prepare(X86_CORE_BASE_CPU_PROFILE_80386, &state, LIB_FALSE);
    if (!failed) {
        failed = !ibmpc_hardware_test_board_base_cli_sti_real_entry(state.machine, 0u);
        failed |= x86_core_base_machine_memory_write(state.machine, 0u, &hlt,
            sizeof(hlt)) != LIB_STATUS_OK;
    }
    if (!failed) {
        ibmpc_hardware_test_board_base_hlt_seed(&state);
        ibmpc_hardware_test_board_base_composition_machine_fixture_write_register(state.machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS,
            ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine).eflags & (~X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF));
        before = ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine);
        lib_memory_set(&source, 0, sizeof(source));
        ibmpc_hardware_test_board_base_pic_bind_source(&source,
            state.board->shared_pic_master,
            state.board->shared_pic_slave, 0u);
        ibmpc_hardware_board_base_pic_irq_source_assert(source);
        failed = x86_core_base_machine_run(state.machine,
            (x86_core_base_machine_run_budget){ 2u, 0u }, &result) != LIB_STATUS_OK;
        failed |= result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT;
        after = ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine);
        failed |= after.eip != 1u;
        failed |= !ibmpc_hardware_test_board_base_hlt_is_halted(state.machine);
        failed |= after.eflags != before.eflags;
        failed |= !ibmpc_hardware_test_board_base_hlt_gprs_preserved(&before, &after);
        failed |= !ibmpc_hardware_test_board_base_support_instruction_segments_same(&before, &after);
        failed |= !(((ibmpc_hardware_test_board_base_pic_read(state.board->shared_pic_master, 0x0au)) & (IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_IRR_IRQ(0u))) != 0u);
        failed |= (((ibmpc_hardware_test_board_base_pic_read(state.board->shared_pic_master, 0x0bu)) & (IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_ISR_IRQ(0u))) != 0u);
        ibmpc_hardware_board_base_pic_irq_source_deassert(source);
    }
    x86_core_base_machine_destroy(state.machine);
    return !failed;
}

lib_i32 main(void)
{
    if (!ibmpc_hardware_test_board_base_hlt_test_defaults()) return 1;
    if (!ibmpc_hardware_test_board_base_hlt_test_attributes_and_rejections()) return 1;
    if (!ibmpc_hardware_test_board_base_hlt_test_protected()) return 1;
    if (!ibmpc_hardware_test_board_base_hlt_test_vm86()) return 1;
    if (!ibmpc_hardware_test_board_base_hlt_test_irq()) return 1;
    lib_c_printf("HLT:OK\n");
    lib_c_printf("HLT-PROFILES:OK\n");
    return 0;
}
