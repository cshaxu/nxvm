#include "lib/types/file_interface.h"
#include "pic_fixture.h"
#include "ibmpc-hardware/board-base/machine_board_state.h"
#include "lib/types/memory_interface.h"
#define main cli_sti_main
#include "machine_cli_sti_interrupt_smoke.c"
#include "support/instruction_fixture.h"

#undef main

static lib_i32 ibmpc_hardware_test_board_base_cli_sti_gprs_preserved(const x86_core_base_cpu_debug_cpu_snapshot *before,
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

static lib_i32 ibmpc_hardware_test_board_base_cli_sti_test_80286_defaults(void)
{
    static const lib_u8 opcodes[] = { 0xfau, 0xfbu };
    const lib_u32 preserved = X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_PF |
        X86_CORE_BASE_CPU_DEBUG_EFLAGS_AF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_SF |
        X86_CORE_BASE_CPU_DEBUG_EFLAGS_DF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_OF;
    lib_u8 opcode_index;

    for (opcode_index = 0u;
        opcode_index != sizeof(opcodes) / sizeof(opcodes[0]);
        ++opcode_index) {
        ibmpc_hardware_test_board_base_cli_sti_machine state;
        x86_core_base_cpu_debug_cpu_snapshot before = {0};
        x86_core_base_cpu_debug_cpu_snapshot after = {0};
        lib_u32 expected;
        lib_i32 failed = !ibmpc_hardware_test_board_base_cli_sti_prepare(X86_CORE_BASE_CPU_PROFILE_80286, &state, LIB_FALSE);

        if (!failed) {
            ibmpc_hardware_test_board_base_composition_machine_fixture_write_register(state.machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS, preserved |
                (opcodes[opcode_index] == 0xfau ? X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF : 0u));
            before = ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine);
            expected = (before.eflags & ~X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF) |
                (opcodes[opcode_index] == 0xfbu ? X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF : 0u);
            failed = !ibmpc_hardware_test_board_base_cli_sti_run(&state, &opcodes[opcode_index], 1u, 1u,
                &after);
            failed |= after.eip != 1u;
            failed |= after.eflags != expected;
            failed |= !ibmpc_hardware_test_board_base_cli_sti_gprs_preserved(&before, &after);
            failed |= !ibmpc_hardware_test_board_base_support_instruction_segments_same(&before, &after);
        }
        x86_core_base_machine_destroy(state.machine);
        if (failed)
            return 0;
    }
    return 1;
}

static lib_i32 ibmpc_hardware_test_board_base_cli_sti_test_80286_irq_contracts(void)
{
    static const lib_u8 cli_nop[] = { 0xfau, 0x90u };
    static const lib_u8 sti_nop[] = { 0xfbu, 0x90u };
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
    lib_i32 failed = !ibmpc_hardware_test_board_base_cli_sti_prepare(X86_CORE_BASE_CPU_PROFILE_80286, &state, LIB_FALSE);

    if (!failed) {
        failed = !ibmpc_hardware_test_board_base_cli_sti_real_entry(state.machine, 0u);
        failed |= x86_core_base_machine_memory_write(state.machine, 0u, cli_nop,
            sizeof(cli_nop)) != LIB_STATUS_OK;
    }
    if (!failed) {
        ibmpc_hardware_test_board_base_composition_machine_fixture_write_register(state.machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS,
            ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine).eflags | (X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF));
        before = ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine);
        lib_memory_set(&source, 0, sizeof(source));
        ibmpc_hardware_test_board_base_pic_bind_source(&source,
            state.board->shared_pic_master,
            state.board->shared_pic_slave, 0u);
        ibmpc_hardware_board_base_pic_irq_source_assert(source);
        failed = x86_core_base_machine_run(state.machine,
            (x86_core_base_machine_run_budget){ 2u, 0u }, &result) != LIB_STATUS_OK;
        failed |= result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET;
        after = ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine);
        failed |= after.eip != 2u;
        failed |= after.eflags !=
            (before.eflags & ~X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF);
        failed |= !ibmpc_hardware_test_board_base_cli_sti_gprs_preserved(&before, &after);
        failed |= !ibmpc_hardware_test_board_base_support_instruction_segments_same(&before, &after);
        failed |= !(((ibmpc_hardware_test_board_base_pic_read(state.board->shared_pic_master, 0x0au)) & (IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_IRR_IRQ(0u))) != 0u);
        failed |= (((ibmpc_hardware_test_board_base_pic_read(state.board->shared_pic_master, 0x0bu)) & (IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_ISR_IRQ(0u))) != 0u);
        ibmpc_hardware_board_base_pic_irq_source_deassert(source);
    }
    x86_core_base_machine_destroy(state.machine);
    if (failed)
        return 0;

    failed = !ibmpc_hardware_test_board_base_cli_sti_prepare(X86_CORE_BASE_CPU_PROFILE_80286, &state, LIB_FALSE);
    if (!failed) {
        failed = !ibmpc_hardware_test_board_base_cli_sti_real_entry(state.machine, 0u);
        failed |= x86_core_base_machine_memory_write(state.machine, vector * 4u,
            &offset, sizeof(offset)) != LIB_STATUS_OK;
        failed |= x86_core_base_machine_memory_write(state.machine, vector * 4u + 2u,
            &segment, sizeof(segment)) != LIB_STATUS_OK;
        failed |= x86_core_base_machine_memory_write(state.machine, offset, &hlt,
            sizeof(hlt)) != LIB_STATUS_OK;
        failed |= x86_core_base_machine_memory_write(state.machine, 0u, sti_nop,
            sizeof(sti_nop)) != LIB_STATUS_OK;
    }
    if (!failed) {
        ibmpc_hardware_test_board_base_composition_machine_fixture_write_register(state.machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS,
            ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine).eflags & (~X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF));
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
        failed |= result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET;
        after = ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine);
        failed |= after.eip != offset;
        failed |= (((after.eflags) & (X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF)) != 0u);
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
        failed |= frame_ip != 2u;
    }
    x86_core_base_machine_destroy(state.machine);
    return !failed;
}

static lib_i32 ibmpc_hardware_test_board_base_cli_sti_test_prefixes(void)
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
    lib_u8 profile;

    for (profile = 0u; profile != sizeof(legacy) / sizeof(legacy[0]);
        ++profile) {
        lib_u8 prefix;

        for (prefix = 0u; prefix != sizeof(prefixes) / sizeof(prefixes[0]);
            ++prefix) {
            lib_u8 opcode;

            for (opcode = 0xfau; opcode <= 0xfbu; ++opcode) {
                ibmpc_hardware_test_board_base_cli_sti_machine state;
                x86_core_base_cpu_diagnostic diagnostic;
                x86_core_base_machine_run_result result;
                lib_status status;
                x86_core_base_cpu_debug_cpu_snapshot before = {0};
                x86_core_base_cpu_debug_cpu_snapshot after = {0};
                lib_u8 code[] = { prefixes[prefix][0], opcode, 0u };
                lib_u8 bytes = prefix == 2u ? 3u : 2u;
                lib_i32 failed = !ibmpc_hardware_test_board_base_cli_sti_prepare(legacy[profile], &state, LIB_TRUE);

                if (prefix == 2u) {
                    code[1] = prefixes[prefix][1];
                    code[2] = opcode;
                }
                if (!failed) {
                    /* REAL_UD_TERMINAL_IVT_REJECT: installed before freeze. */
                    before = ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine);
                    failed |= x86_core_base_machine_memory_write(state.machine, 0u, code,
                        bytes) != LIB_STATUS_OK;
                    status = x86_core_base_machine_run(state.machine,
                        (x86_core_base_machine_run_budget){ 1u, 0u }, &result);
                    failed |= status != LIB_STATUS_INTERNAL_ERROR;
                    after = ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine);
                    failed |= x86_core_base_machine_get_cpu_diagnostic(state.machine,
                        &diagnostic) != LIB_STATUS_OK;
                    failed |= !diagnostic.first_fault.valid;
                    failed |= !(((diagnostic.first_fault.exception_mask) & (legacy[profile] == X86_CORE_BASE_CPU_PROFILE_8086 ?
                            X86_CORE_BASE_VCPUINS_EXCEPT_UD : X86_CORE_BASE_VCPUINS_EXCEPT_CE)) != 0u);
                    failed |= lib_memory_compare(&before, &after, sizeof(before)) != 0;
                }
                x86_core_base_machine_destroy(state.machine);
                if (failed)
                    return 0;
            }
        }
    }
    return 1;
}

static lib_i32 ibmpc_hardware_test_board_base_cli_sti_test_386_prefix_and_lock(void)
{
    static const lib_u8 prefixes[][2] = {
        { 0x66u, 0u },
        { 0x67u, 0u },
        { 0x66u, 0x67u }
    };
    lib_u8 attribute;

    for (attribute = 0u; attribute != sizeof(prefixes) / sizeof(prefixes[0]);
        ++attribute) {
        lib_u8 opcode;

        for (opcode = 0xfau; opcode <= 0xfbu; ++opcode) {
            ibmpc_hardware_test_board_base_cli_sti_machine state;
            x86_core_base_cpu_diagnostic diagnostic;
            x86_core_base_cpu_debug_cpu_snapshot before = {0};
            x86_core_base_cpu_debug_cpu_snapshot after = {0};
            lib_u8 code[] = { prefixes[attribute][0], opcode, 0u };
            lib_u8 bytes = attribute == 2u ? 3u : 2u;
            lib_u32 expected_flags;
            lib_i32 failed = !ibmpc_hardware_test_board_base_cli_sti_prepare(X86_CORE_BASE_CPU_PROFILE_80386, &state, LIB_FALSE);

            if (attribute == 2u) {
                code[1] = prefixes[attribute][1];
                code[2] = opcode;
            }
            if (!failed) {
                ibmpc_hardware_test_board_base_composition_machine_fixture_write_register(state.machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS, X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF |
                    X86_CORE_BASE_CPU_DEBUG_EFLAGS_DF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_OF |
                    (opcode == 0xfau ? X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF : 0u));
                before = ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine);
                expected_flags = (before.eflags & ~X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF) |
                    (opcode == 0xfbu ? X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF : 0u);
                failed = !ibmpc_hardware_test_board_base_cli_sti_run(&state, code, bytes, 1u, &after);
                failed |= after.eip != bytes;
                failed |= after.eflags != expected_flags;
                failed |= !ibmpc_hardware_test_board_base_cli_sti_gprs_preserved(&before, &after);
                failed |= !ibmpc_hardware_test_board_base_support_instruction_segments_same(&before, &after);
                failed |= x86_core_base_machine_get_cpu_diagnostic(state.machine,
                    &diagnostic) != LIB_STATUS_OK;
                failed |= diagnostic.first_fault.valid;
            }
            x86_core_base_machine_destroy(state.machine);
            if (failed)
                return 0;
        }
    }
    for (attribute = 0u; attribute != 4u; ++attribute) {
        lib_u8 opcode;

        for (opcode = 0xfau; opcode <= 0xfbu; ++opcode) {
            ibmpc_hardware_test_board_base_cli_sti_machine state;
            x86_core_base_cpu_diagnostic diagnostic;
            x86_core_base_machine_run_result result;
            lib_status status;
            x86_core_base_cpu_debug_cpu_snapshot before = {0};
            x86_core_base_cpu_debug_cpu_snapshot after = {0};
            lib_u8 code[] = { 0xf0u, opcode, 0u, 0u };
            lib_u8 bytes = attribute == 0u ? 2u :
                attribute == 3u ? 4u : 3u;
            lib_i32 failed = !ibmpc_hardware_test_board_base_cli_sti_prepare(X86_CORE_BASE_CPU_PROFILE_80386, &state, LIB_TRUE);

            if (attribute != 0u) {
                code[1] = prefixes[attribute - 1u][0];
                code[2] = opcode;
            }
            if (attribute == 3u) {
                code[2] = prefixes[2][1];
                code[3] = opcode;
            }
            if (!failed) {
                /* REAL_UD_TERMINAL_IVT_REJECT: installed before freeze. */
                before = ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine);
                failed |= x86_core_base_machine_memory_write(state.machine, 0u, code,
                    bytes) != LIB_STATUS_OK;
                status = x86_core_base_machine_run(state.machine,
                    (x86_core_base_machine_run_budget){ 1u, 0u }, &result);
                failed |= status != LIB_STATUS_INTERNAL_ERROR;
                after = ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine);
                failed |= x86_core_base_machine_get_cpu_diagnostic(state.machine,
                    &diagnostic) != LIB_STATUS_OK;
                failed |= !diagnostic.first_fault.valid;
                failed |= !(((diagnostic.first_fault.exception_mask) & (X86_CORE_BASE_VCPUINS_EXCEPT_CE)) != 0u);
                failed |= lib_memory_compare(&before, &after, sizeof(before)) != 0;
            }
            x86_core_base_machine_destroy(state.machine);
            if (failed)
                return 0;
        }
    }
    return 1;
}

lib_i32 main(void)
{
    if (cli_sti_main() != 0)
        return 1;
    if (!ibmpc_hardware_test_board_base_cli_sti_test_80286_defaults())
        return 1;
    if (!ibmpc_hardware_test_board_base_cli_sti_test_80286_irq_contracts())
        return 1;
    if (!ibmpc_hardware_test_board_base_cli_sti_test_prefixes())
        return 1;
    if (!ibmpc_hardware_test_board_base_cli_sti_test_386_prefix_and_lock())
        return 1;
    lib_c_printf("CLI-STI:OK\n");
    lib_c_printf("CLI-STI-PROFILES:OK\n");
    return 0;
}
