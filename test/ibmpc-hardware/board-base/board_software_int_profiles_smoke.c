#include "lib/types/test_interface.h"
#include "lib/types/file_interface.h"
#include "pic_fixture.h"
#include "ibmpc-hardware/board-base/machine_board_state.h"
#include "lib/types/memory_interface.h"
#include "board_board_fixture_interface.h"
#define main cli_sti_main
#include "machine_cli_sti_interrupt_smoke.c"
#undef main

#define main interrupt_entry_main
#include "machine_interrupt_entry_smoke.c"
#include "support/instruction_fixture.h"

#undef main

typedef struct ibmpc_hardware_test_board_base_software_int_form {
    lib_u8 vector;
    lib_u8 opcode[2];
    lib_u8 bytes;
    lib_i32 requires_overflow;
} ibmpc_hardware_test_board_base_software_int_form;

static lib_bool ibmpc_hardware_test_board_base_software_int_is_halted(const x86_core_base_machine_context *machine)
{
    x86_core_base_cpu_state state;
    if (x86_core_base_machine_get_cpu_state(machine, &state) != LIB_STATUS_OK)
        lib_test_assert(LIB_FALSE);
    return state.halted != 0u;
}

static lib_i32 ibmpc_hardware_test_board_base_software_int_gprs_same(const x86_core_base_cpu_debug_cpu_snapshot *before,
    const x86_core_base_cpu_debug_cpu_snapshot *after)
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

static lib_i32 ibmpc_hardware_test_board_base_software_int_run_shutdown(ibmpc_hardware_test_board_base_interrupt_entry_machine *state,
    x86_core_base_cpu_debug_cpu_snapshot *out_cpu,
    x86_core_base_cpu_diagnostic *out_diagnostic)
{
    x86_core_base_machine_run_result result;
    const lib_status status = ibmpc_hardware_test_board_base_composition_machine_fixture_run_after_delivery(
        state->machine, (x86_core_base_machine_run_budget){32u, 0u}, &result);

    if (x86_core_base_machine_get_cpu_diagnostic(state->machine, out_diagnostic) !=
        LIB_STATUS_OK) return 0;
    *out_cpu = ibmpc_hardware_test_board_base_composition_capture_cpu(state->machine);
    return ibmpc_hardware_test_board_base_machine_fixture_shutdown_wait(status, &result);
}

static void ibmpc_hardware_test_board_base_software_int_seed(ibmpc_hardware_test_board_base_cli_sti_machine *state, lib_u32 flags)
{
    const x86_core_base_cpu_debug_register_patch patch = {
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
            [X86_CORE_BASE_CPU_DEBUG_ESP] = 0x8000u,
            [X86_CORE_BASE_CPU_DEBUG_EBP] = 0x120u,
            [X86_CORE_BASE_CPU_DEBUG_ESI] = 0x10u,
            [X86_CORE_BASE_CPU_DEBUG_EDI] = 0x20u,
            [X86_CORE_BASE_CPU_DEBUG_EFLAGS] = flags
        }
    };
    if (x86_core_base_machine_debug_patch_registers(state->machine, &patch) != LIB_STATUS_OK)
        lib_test_assert(LIB_FALSE);
}

static lib_u16 ibmpc_hardware_test_board_base_software_int_real_flags_image(
    x86_core_base_cpu_profile profile, lib_u16 flags)
{
    if (profile < X86_CORE_BASE_CPU_PROFILE_80286) flags &= 0x0fffu;
    return (lib_u16)((flags & ~0x802au) | 0x02u);
}

static lib_u16 ibmpc_hardware_test_board_base_software_int_real_flags_known_mask(
    x86_core_base_cpu_profile profile)
{
    if (profile < X86_CORE_BASE_CPU_PROFILE_80286) return 0x0fd5u;
    return 0x7fd5u;
}

static lib_i32 ibmpc_hardware_test_board_base_software_int_prepare_real(ibmpc_hardware_test_board_base_cli_sti_machine *state,
    x86_core_base_cpu_profile profile, const ibmpc_hardware_test_board_base_software_int_form *form,
    const lib_u8 *prefix, lib_u8 prefix_bytes)
{
    static const lib_u8 hlt = 0xf4u;
    const lib_u16 offset = 0x0100u;
    const lib_u16 segment = 0u;
    lib_u8 code[5] = { 0u };

    lib_memory_copy(code, prefix, prefix_bytes);
    lib_memory_copy(code + prefix_bytes, form->opcode, form->bytes);
    return ibmpc_hardware_test_board_base_cli_sti_prepare(profile, state, LIB_FALSE) &&
        ibmpc_hardware_test_board_base_cli_sti_real_entry(state->machine, 0u) &&
        x86_core_base_machine_memory_write(state->machine, form->vector * 4u, &offset,
            sizeof(offset)) == LIB_STATUS_OK &&
        x86_core_base_machine_memory_write(state->machine, form->vector * 4u + 2u,
            &segment, sizeof(segment)) == LIB_STATUS_OK &&
        x86_core_base_machine_memory_write(state->machine, offset, &hlt, sizeof(hlt)) ==
            LIB_STATUS_OK && x86_core_base_machine_memory_write(state->machine, 0u,
            code, prefix_bytes + form->bytes) == LIB_STATUS_OK;
}

static lib_i32 ibmpc_hardware_test_board_base_software_int_check_real_frame(ibmpc_hardware_test_board_base_cli_sti_machine *state,
    const x86_core_base_cpu_debug_cpu_snapshot *before, const x86_core_base_cpu_debug_cpu_snapshot *after, lib_u32 return_ip,
    lib_u8 width, x86_core_base_cpu_profile profile)
{
    if (width == 2u) {
        lib_u16 frame[3] = { 0u, 0u, 0u };

        return x86_core_base_machine_memory_inspect(state->machine,
                after->ss.base + (lib_u16)after->esp,
                (void *)frame, sizeof(frame)) == LIB_STATUS_OK &&
            frame[0] == return_ip && frame[1] == before->cs.selector &&
            (frame[2] & ibmpc_hardware_test_board_base_software_int_real_flags_known_mask(profile)) ==
            (ibmpc_hardware_test_board_base_software_int_real_flags_image(profile,
                (lib_u16)before->eflags) &
                ibmpc_hardware_test_board_base_software_int_real_flags_known_mask(profile)) &&
            (profile != X86_CORE_BASE_CPU_PROFILE_80386 ||
                (frame[2] & 0x8000u) == 0u);
    }
    {
        lib_u32 frame[3] = { 0u, 0u, 0u };

        return x86_core_base_machine_memory_inspect(state->machine,
                after->ss.base + after->esp,
                (void *)frame, sizeof(frame)) == LIB_STATUS_OK &&
            frame[0] == return_ip && frame[1] == before->cs.selector &&
            (frame[2] & ibmpc_hardware_test_board_base_software_int_real_flags_known_mask(profile)) ==
            (ibmpc_hardware_test_board_base_software_int_real_flags_image(profile,
                (lib_u16)before->eflags) &
                ibmpc_hardware_test_board_base_software_int_real_flags_known_mask(profile)) &&
            (profile != X86_CORE_BASE_CPU_PROFILE_80386 ||
                (frame[2] & 0x8000u) == 0u);
    }
}

static lib_i32 ibmpc_hardware_test_board_base_software_int_real_transfer(x86_core_base_cpu_profile profile,
    const ibmpc_hardware_test_board_base_software_int_form *form, const lib_u8 *prefix, lib_u8 prefix_bytes)
{
    const lib_u32 flags = X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_PF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF |
        X86_CORE_BASE_CPU_DEBUG_EFLAGS_TF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_DF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_OF | 0x8000u;
    const lib_u8 width = prefix_bytes != 0u && prefix[0] == 0x66u ? 4u : 2u;
    ibmpc_hardware_test_board_base_cli_sti_machine state;
    x86_core_base_cpu_diagnostic diagnostic;
    x86_core_base_machine_run_result result;
    x86_core_base_cpu_debug_cpu_snapshot before;
    x86_core_base_cpu_debug_cpu_snapshot after;
    lib_status status;
    lib_u32 return_ip = prefix_bytes + form->bytes;
    lib_i32 failed = !ibmpc_hardware_test_board_base_software_int_prepare_real(&state, profile, form, prefix,
        prefix_bytes);

    if (!failed) {
        ibmpc_hardware_test_board_base_software_int_seed(&state, flags);
        before = ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine);
        status = x86_core_base_machine_run(state.machine,
            (x86_core_base_machine_run_budget){ 2u, 0u }, &result);
        after = ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine);
        failed |= x86_core_base_machine_get_cpu_diagnostic(state.machine, &diagnostic) !=
            LIB_STATUS_OK;
        failed |= status != LIB_STATUS_OK;
        if (!failed) failed |= result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT;
        if (!failed) failed |= diagnostic.first_fault.valid;
        failed |= after.eip != 0x0101u;
        failed |= !ibmpc_hardware_test_board_base_software_int_is_halted(state.machine);
        failed |= after.esp != before.esp - 3u * width;
        failed |= after.eflags != (before.eflags &
            ~(X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_TF));
        failed |= after.eax != before.eax;
        failed |= after.ecx != before.ecx;
        failed |= after.edx != before.edx;
        failed |= after.ebx != before.ebx;
        failed |= after.ebp != before.ebp;
        failed |= after.esi != before.esi;
        failed |= after.edi != before.edi;
        failed |= !ibmpc_hardware_test_board_base_support_instruction_segments_same(&before, &after);
        failed |= !ibmpc_hardware_test_board_base_software_int_check_real_frame(&state, &before, &after,
            return_ip, width, profile);
    }
    x86_core_base_machine_destroy(state.machine);
    return !failed;
}

static lib_i32 ibmpc_hardware_test_board_base_software_int_real_into_clear(x86_core_base_cpu_profile profile,
    const lib_u8 *prefix, lib_u8 prefix_bytes)
{
    const ibmpc_hardware_test_board_base_software_int_form into = { 0x04u, { 0xceu, 0u }, 1u, 1 };
    const lib_u32 flags = X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_PF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF |
        X86_CORE_BASE_CPU_DEBUG_EFLAGS_DF;
    static const lib_u8 hlt = 0xf4u;
    ibmpc_hardware_test_board_base_cli_sti_machine state;
    x86_core_base_cpu_diagnostic diagnostic;
    x86_core_base_machine_run_result result;
    x86_core_base_cpu_debug_cpu_snapshot before;
    x86_core_base_cpu_debug_cpu_snapshot after;
    lib_status status;
    lib_u8 code[5] = { 0u };
    lib_i32 failed = !ibmpc_hardware_test_board_base_cli_sti_prepare(profile, &state, LIB_FALSE);

    if (!failed) {
        lib_memory_copy(code, prefix, prefix_bytes);
        code[prefix_bytes] = into.opcode[0];
        code[prefix_bytes + 1u] = hlt;
        failed = !ibmpc_hardware_test_board_base_cli_sti_real_entry(
            state.machine, 0u);
        failed |= x86_core_base_machine_memory_write(state.machine, 0u, code,
            prefix_bytes + 2u) != LIB_STATUS_OK;
    }
    if (!failed) {
        ibmpc_hardware_test_board_base_software_int_seed(&state, flags);
        before = ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine);
        status = x86_core_base_machine_run(state.machine,
            (x86_core_base_machine_run_budget){ 2u, 0u }, &result);
        after = ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine);
        failed |= x86_core_base_machine_get_cpu_diagnostic(state.machine, &diagnostic) !=
            LIB_STATUS_OK;
        failed |= status != LIB_STATUS_OK;
        if (!failed) failed |= result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT;
        if (!failed) failed |= diagnostic.first_fault.valid;
        failed |= after.eip != prefix_bytes + 2u;
        failed |= !ibmpc_hardware_test_board_base_software_int_is_halted(state.machine);
        failed |= !ibmpc_hardware_test_board_base_software_int_gprs_same(&before, &after);
        failed |= after.eflags != before.eflags;
        failed |= !ibmpc_hardware_test_board_base_support_instruction_segments_same(&before, &after);
    }
    x86_core_base_machine_destroy(state.machine);
    return !failed;
}

static lib_i32 ibmpc_hardware_test_board_base_software_int_test_real_forms(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086,
        X86_CORE_BASE_CPU_PROFILE_8088,
        X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286,
        X86_CORE_BASE_CPU_PROFILE_80386
    };
    static const ibmpc_hardware_test_board_base_software_int_form forms[] = {
        { 0x03u, { 0xccu, 0u }, 1u, 0 },
        { 0x31u, { 0xcdu, 0x31u }, 2u, 0 },
        { 0x04u, { 0xceu, 0u }, 1u, 1 }
    };
    static const lib_u8 no_prefix[] = { 0u };
    static const lib_u8 prefixes[][2] = {
        { 0x66u, 0u },
        { 0x67u, 0u },
        { 0x66u, 0x67u }
    };
    lib_u8 profile;

    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]);
        ++profile) {
        lib_u8 form;

        for (form = 0u; form != sizeof(forms) / sizeof(forms[0]); ++form) {
            if (!ibmpc_hardware_test_board_base_software_int_real_transfer(profiles[profile], &forms[form],
                    no_prefix, 0u))
                return 0;
        }
        if (!ibmpc_hardware_test_board_base_software_int_real_into_clear(profiles[profile], no_prefix, 0u))
            return 0;
    }
    for (profile = 0u; profile != sizeof(prefixes) / sizeof(prefixes[0]);
        ++profile) {
        lib_u8 form;
        lib_u8 prefix_bytes = profile == 2u ? 2u : 1u;

        for (form = 0u; form != sizeof(forms) / sizeof(forms[0]); ++form) {
            if (!ibmpc_hardware_test_board_base_software_int_real_transfer(X86_CORE_BASE_CPU_PROFILE_80386,
                    &forms[form], prefixes[profile], prefix_bytes))
                return 0;
        }
        if (!ibmpc_hardware_test_board_base_software_int_real_into_clear(X86_CORE_BASE_CPU_PROFILE_80386,
                prefixes[profile], prefix_bytes))
            return 0;
    }
    return 1;
}


static lib_i32 ibmpc_hardware_test_board_base_software_int_test_protected(void)
{
    static const ibmpc_hardware_test_board_base_software_int_form forms[] = {
        { 0x03u, { 0xccu, 0u }, 1u, 0 },
        { IBMPC_HARDWARE_TEST_BOARD_BASE_IE_VECTOR, { 0xcdu, IBMPC_HARDWARE_TEST_BOARD_BASE_IE_VECTOR }, 2u, 0 },
        { 0x04u, { 0xceu, 0u }, 1u, 1 }
    };
    lib_u8 form;

    for (form = 0u; form != sizeof(forms) / sizeof(forms[0]); ++form) {
        ibmpc_hardware_test_board_base_interrupt_entry_machine state;
        x86_core_base_cpu_diagnostic diagnostic;
        x86_core_base_cpu_debug_cpu_snapshot after;
        lib_u32 frame[3] = { 0u, 0u, 0u };
        lib_u8 code[2] = { forms[form].opcode[0], forms[form].opcode[1] };
        lib_u32 flags = 0x00000302u |
            (forms[form].requires_overflow ? X86_CORE_BASE_CPU_DEBUG_EFLAGS_OF : 0u);
        lib_i32 failed = !ibmpc_hardware_test_board_base_ie_prepare(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_NEGATIVE_NONE,
            IBMPC_HARDWARE_TEST_BOARD_BASE_IE_INTGATE_32);

        if (!failed) {
            failed = !ibmpc_hardware_test_board_base_ie_install_gate(&state, forms[form].vector, 0x0008u,
                0xeeu);
            failed |= !ibmpc_hardware_test_board_base_ie_write(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_IE_CODE_BASE, code,
                forms[form].bytes);
            ibmpc_hardware_test_board_base_composition_machine_fixture_write_register(state.machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS, flags);
            failed |= !ibmpc_hardware_test_board_base_ie_run(&state, 0, &after, &diagnostic);
        }
        if (!failed) {
            failed |= diagnostic.first_fault.valid;
            failed |= after.cs.selector != 0x0008u;
            failed |= after.eip != IBMPC_HARDWARE_TEST_BOARD_BASE_IE_HANDLER_OFFSET + 1u;
            failed |= after.esp != IBMPC_HARDWARE_TEST_BOARD_BASE_IE_STACK_BASE - 12u;
            failed |= (((after.eflags) & (X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF)) != 0u);
            failed |= (((after.eflags) & (X86_CORE_BASE_CPU_DEBUG_EFLAGS_TF)) != 0u);
            failed |= !ibmpc_hardware_test_board_base_ie_read(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_IE_STACK_BASE - 12u, frame,
                sizeof(frame));
            failed |= frame[0] != forms[form].bytes;
            failed |= frame[1] != 0x0008u;
            failed |= frame[2] != flags;
        }
        x86_core_base_machine_destroy(state.machine);
        if (failed)
            return 0;
    }
    for (form = 0u; form != sizeof(forms) / sizeof(forms[0]); ++form) {
        ibmpc_hardware_test_board_base_interrupt_entry_machine state;
        x86_core_base_cpu_diagnostic diagnostic;
        x86_core_base_cpu_debug_cpu_snapshot before;
        x86_core_base_cpu_debug_cpu_snapshot after;
        lib_u8 code[2] = { forms[form].opcode[0], forms[form].opcode[1] };
        lib_i32 failed = !ibmpc_hardware_test_board_base_ie_prepare(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_NEGATIVE_NONE,
            IBMPC_HARDWARE_TEST_BOARD_BASE_IE_INTGATE_32);

        if (!failed) {
            failed = !ibmpc_hardware_test_board_base_ie_prepare_user_code(&state);
            failed |= !ibmpc_hardware_test_board_base_ie_install_gate(&state, forms[form].vector, 0x000bu,
                0x8eu);
            failed |= !ibmpc_hardware_test_board_base_ie_write(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_IE_CODE_BASE, code,
                forms[form].bytes);
            ibmpc_hardware_test_board_base_composition_machine_fixture_write_register(state.machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS, 0x00000302u |
                (forms[form].requires_overflow ? X86_CORE_BASE_CPU_DEBUG_EFLAGS_OF : 0u));
            before = ibmpc_hardware_test_board_base_composition_capture_cpu(
                state.machine);
            failed |= !ibmpc_hardware_test_board_base_software_int_run_shutdown(&state, &after,
                &diagnostic);
            if (!failed) failed |= diagnostic.first_fault.valid ||
                !diagnostic.last_delivered_exception.valid ||
                !(((diagnostic.last_delivered_exception.exception_mask) & (X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN)) != 0u) ||
                lib_memory_compare(&before, &after, sizeof(before)) != 0;
        }
        x86_core_base_machine_destroy(state.machine);
        if (failed)
            return 0;
    }
    return 1;
}

static lib_i32 ibmpc_hardware_test_board_base_software_int_test_protected_faults_and_vm86(void)
{
    ibmpc_hardware_test_board_base_interrupt_entry_machine state;
    x86_core_base_cpu_diagnostic diagnostic;
    x86_core_base_cpu_debug_cpu_snapshot before;
    x86_core_base_cpu_debug_cpu_snapshot after;
    lib_u8 target_access = 0x92u;
    lib_i32 failed = !ibmpc_hardware_test_board_base_ie_prepare(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_NEGATIVE_IDT_LIMIT,
        IBMPC_HARDWARE_TEST_BOARD_BASE_IE_INTGATE_32);

    if (!failed) {
        before = ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine);
        failed = !ibmpc_hardware_test_board_base_software_int_run_shutdown(&state, &after, &diagnostic);
        if (!failed) failed |= diagnostic.first_fault.valid ||
            !diagnostic.last_delivered_exception.valid ||
            !(((diagnostic.last_delivered_exception.exception_mask) & (X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN)) != 0u) ||
            lib_memory_compare(&before, &after, sizeof(before)) != 0;
    }
    x86_core_base_machine_destroy(state.machine);
    if (failed)
        return 0;

    failed = !ibmpc_hardware_test_board_base_ie_prepare(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_INTERRUPT_ENTRY_NEGATIVE_NONE,
        IBMPC_HARDWARE_TEST_BOARD_BASE_IE_INTGATE_32);
    if (!failed) {
        failed = !ibmpc_hardware_test_board_base_ie_write(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_IE_GDT_BASE + 13u, &target_access,
            sizeof(target_access));
        before = ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine);
        failed |= !ibmpc_hardware_test_board_base_software_int_run_shutdown(&state, &after, &diagnostic);
        if (!failed) failed |= diagnostic.first_fault.valid ||
            !diagnostic.last_delivered_exception.valid ||
            !(((diagnostic.last_delivered_exception.exception_mask) & (X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN)) != 0u) ||
            lib_memory_compare(&before, &after, sizeof(before)) != 0;
    }
    x86_core_base_machine_destroy(state.machine);
    if (failed)
        return 0;

    ibmpc_hardware_test_board_base_cli_sti_machine vm86;
    const lib_u8 code[] = {0xcdu,IBMPC_HARDWARE_TEST_BOARD_BASE_IE_VECTOR};
    const lib_u8 empty_gate[8] = {0};
    failed = !ibmpc_hardware_test_board_base_cli_sti_prepare_mode(&vm86, 2u,
        X86_CORE_BASE_CPU_DEBUG_EFLAGS_VM | X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF | 2u);
    if (!failed) {
        failed = x86_core_base_machine_memory_write(vm86.machine, 0u, code, sizeof(code)) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(vm86.machine, 0x400u + 13u * 8u,
                empty_gate, sizeof(empty_gate)) != LIB_STATUS_OK;
        before = ibmpc_hardware_test_board_base_composition_capture_cpu(vm86.machine);
        x86_core_base_machine_run_result result;
        const lib_status status = x86_core_base_machine_run(vm86.machine,
            (x86_core_base_machine_run_budget){1u,0u}, &result);
        after = ibmpc_hardware_test_board_base_composition_capture_cpu(vm86.machine);
        failed |= !ibmpc_hardware_test_board_base_machine_fixture_shutdown_wait(status, &result) ||
            x86_core_base_machine_get_cpu_diagnostic(vm86.machine, &diagnostic) != LIB_STATUS_OK ||
            diagnostic.first_fault.valid ||
            !diagnostic.last_delivered_exception.valid ||
            !(((diagnostic.last_delivered_exception.exception_mask) & (X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN)) != 0u) ||
            lib_memory_compare(&before, &after, sizeof(before)) != 0;
    }
    x86_core_base_machine_destroy(vm86.machine);
    return !failed;
}

static lib_i32 ibmpc_hardware_test_board_base_software_int_test_pic_boundary(void)
{
    const ibmpc_hardware_test_board_base_software_int_form form = { 0x31u, { 0xcdu, 0x31u }, 2u, 0 };
    const lib_u32 flags = X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF;
    ibmpc_hardware_test_board_base_cli_sti_machine state;
    ibmpc_hardware_board_base_pic_irq_source *source = LIB_NULL;
    x86_core_base_machine_run_result result;
    x86_core_base_cpu_debug_cpu_snapshot after;
    lib_i32 failed = !ibmpc_hardware_test_board_base_software_int_prepare_real(&state,
        X86_CORE_BASE_CPU_PROFILE_80386, &form, (const lib_u8[]){ 0u }, 0u);

    if (!failed) {
        ibmpc_hardware_test_board_base_software_int_seed(&state, flags);
        lib_memory_set(&source, 0, sizeof(source));
        ibmpc_hardware_test_board_base_pic_program_vector(state.board->shared_pic_master, 0x20u);
        ibmpc_hardware_test_board_base_pic_bind_source(&source,
            state.board->shared_pic_master,
            state.board->shared_pic_slave, 0u);
        ibmpc_hardware_board_base_pic_irq_source_assert(source);
        failed = x86_core_base_machine_run(state.machine,
            (x86_core_base_machine_run_budget){ 2u, 0u }, &result) != LIB_STATUS_OK;
        if (!failed) failed |= result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT;
        after = ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine);
        failed |= after.eip != 0x0101u;
        failed |= !ibmpc_hardware_test_board_base_software_int_is_halted(state.machine);
        failed |= (((after.eflags) & (X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF)) != 0u);
        failed |= !(((ibmpc_hardware_test_board_base_pic_read(state.board->shared_pic_master, 0x0au)) & (IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_IRR_IRQ(0u))) != 0u);
        failed |= (((ibmpc_hardware_test_board_base_pic_read(state.board->shared_pic_master, 0x0bu)) & (IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_ISR_IRQ(0u))) != 0u);
        ibmpc_hardware_board_base_pic_irq_source_deassert(source);
    }
    x86_core_base_machine_destroy(state.machine);
    return !failed;
}

lib_i32 main(void)
{
    if (!ibmpc_hardware_test_board_base_software_int_test_real_forms())
        return 1;
    if (!ibmpc_hardware_test_board_base_software_int_test_protected())
        return 1;
    if (!ibmpc_hardware_test_board_base_software_int_test_protected_faults_and_vm86())
        return 1;
    if (!ibmpc_hardware_test_board_base_software_int_test_pic_boundary())
        return 1;
    lib_c_printf("SOFTWARE-INT:OK\n");
    lib_c_printf("INT-IMMEDIATE-PROFILES:OK\n");
    lib_c_printf("INT3-INTO-PROFILES:OK\n");
    return 0;
}
