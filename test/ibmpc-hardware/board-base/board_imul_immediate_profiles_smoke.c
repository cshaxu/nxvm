#include "lib/types/scalar_interface.h"
#include "lib/types/file_interface.h"
#include "cpu_board_limit_fixture.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "ibmpc-hardware/board-base/machine_board_state.h"
#include "pic_fixture.h"
#include "x86-core-base/machine/debug_interface.h"
#include "ibmpc-hardware/board-base/pic_bus_interface.h"
#include "support/instruction_fixture.h"

static void ibmpc_hardware_test_board_base_imul_seed_patch(x86_core_base_cpu_debug_register_patch *patch)
{
    patch->mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EAX) |
        X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ECX) |
        X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EDX) |
        X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EBX) |
        X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ESP) |
        X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EBP) |
        X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ESI) |
        X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EDI) |
        X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EFLAGS);
    patch->values[X86_CORE_BASE_CPU_DEBUG_EAX] = 0xa1a10000u;
    patch->values[X86_CORE_BASE_CPU_DEBUG_ECX] = 0xb2b2fffeu;
    patch->values[X86_CORE_BASE_CPU_DEBUG_EDX] = 0xc3c30000u;
    patch->values[X86_CORE_BASE_CPU_DEBUG_EBX] = 0xd4d40000u;
    patch->values[X86_CORE_BASE_CPU_DEBUG_ESP] = 0x00008000u;
    patch->values[X86_CORE_BASE_CPU_DEBUG_EBP] = 0xe5e50000u;
    patch->values[X86_CORE_BASE_CPU_DEBUG_ESI] = 0x00004000u;
    patch->values[X86_CORE_BASE_CPU_DEBUG_EDI] = 0xf6f60000u;
    patch->values[X86_CORE_BASE_CPU_DEBUG_EFLAGS] =
        X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_DF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF;
}

static lib_i32 ibmpc_hardware_test_board_base_imul_nonparticipants_same(
    const x86_core_base_cpu_debug_cpu_snapshot *before,
    const x86_core_base_cpu_debug_cpu_snapshot *after)
{
    return before->ecx == after->ecx && before->edx == after->edx &&
        before->ebx == after->ebx && before->esp == after->esp &&
        before->ebp == after->ebp && before->esi == after->esi &&
        before->edi == after->edi;
}

static lib_i32 ibmpc_hardware_test_board_base_imul_protected_source_limits(void)
{
    static const lib_u8 ds_code[] = {
        0x69u, 0x06u, 0x10u, 0u, 0xfeu, 0xffu
    };
    x86_core_base_machine_context *machine = LIB_NULL;
    x86_core_base_machine_run_result result = {0};
    x86_core_base_cpu_debug_cpu_snapshot before = {0}, after = {0};
    x86_core_base_cpu_debug_register_patch patch = {0};
    lib_i32 failed = !ibmpc_hardware_test_board_base_cpu_board_limit_prepare(&machine, ds_code,
        sizeof(ds_code), LIB_TRUE, LIB_TRUE);

    if (!failed) {
        ibmpc_hardware_test_board_base_imul_seed_patch(&patch);
        failed = x86_core_base_machine_debug_patch_registers(machine, &patch) !=
                LIB_STATUS_OK ||
            x86_core_base_machine_debug_capture_cpu_snapshot(machine,
                X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &before) !=
                LIB_STATUS_OK ||
            !ibmpc_hardware_test_board_base_machine_fixture_shutdown_wait(x86_core_base_machine_run(machine,
                (x86_core_base_machine_run_budget){1u, 0u}, &result), &result) ||
            x86_core_base_machine_debug_capture_cpu_snapshot(machine,
                X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &after) !=
                LIB_STATUS_OK ||
            after.eip != 0u ||
            after.eax != before.eax ||
            !ibmpc_hardware_test_board_base_imul_nonparticipants_same(&before, &after) ||
            after.eflags != before.eflags ||
            !ibmpc_hardware_test_board_base_support_instruction_segments_same(&before, &after);
    }
    x86_core_base_machine_destroy(machine);
    return !failed;
}

static lib_i32 ibmpc_hardware_test_board_base_imul_irq_no_shadow(void)
{
    static const lib_u8 register_code[] = {
        0x69u, 0xc1u, 0xfeu, 0xffu, 0x90u
    };
    static const lib_u8 memory_code[] = {
        0x69u, 0x06u, 0x00u, 0x40u, 0xfeu, 0xffu, 0x90u
    };
    const ibmpc_hardware_board_base_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE
    };
    const lib_u16 vector_offset = 0x0100u, vector_segment = 0u;
    const lib_u16 source = 0xfffeu;
    const lib_u8 halt = 0xf4u;
    lib_u8 form;

    for (form = 0u; form < 2u; ++form) {
        const lib_u8 *code = form ? memory_code : register_code;
        const lib_u8 instruction_bytes = form ? 6u : 4u;
        x86_core_base_machine_context *machine = LIB_NULL;
        ibmpc_hardware_board_base_state *board = LIB_NULL;
        ibmpc_hardware_board_base_pic_irq_source *source_irq = LIB_NULL;
        x86_core_base_machine_run_result result = {0};
        x86_core_base_cpu_debug_cpu_snapshot before = {0}, after = {0};
        x86_core_base_cpu_debug_register_patch patch = {0};
        lib_u16 frame_ip = 0u, frame_flags = 0u;
        lib_i32 failed = ibmpc_hardware_board_base_create(&config, &machine, &board) !=
                LIB_STATUS_OK ||
            x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
            x86_core_base_machine_reset(machine) != LIB_STATUS_OK;

        if (!failed) {
            ibmpc_hardware_test_board_base_imul_seed_patch(&patch);
            patch.mask |= X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
                X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_DS) |
                X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ES) |
                X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_SS) |
                X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP);
            failed |= x86_core_base_machine_debug_patch_registers(machine, &patch) !=
                    LIB_STATUS_OK ||
                x86_core_base_machine_debug_capture_cpu_snapshot(machine,
                    X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &before) !=
                    LIB_STATUS_OK ||
                x86_core_base_machine_memory_write(machine, 0u, code,
                    form ? sizeof(memory_code) : sizeof(register_code)) !=
                    LIB_STATUS_OK ||
                x86_core_base_machine_memory_write(machine, 0x20u * 4u,
                    &vector_offset, sizeof(vector_offset)) != LIB_STATUS_OK ||
                x86_core_base_machine_memory_write(machine, 0x20u * 4u + 2u,
                    &vector_segment, sizeof(vector_segment)) != LIB_STATUS_OK ||
                x86_core_base_machine_memory_write(machine, 0x0100u, &halt,
                    sizeof(halt)) != LIB_STATUS_OK;
            if (!failed && form)
                failed |= x86_core_base_machine_memory_write(machine, 0x4000u,
                    &source, sizeof(source)) != LIB_STATUS_OK;
        }
        if (!failed) {
            ibmpc_hardware_test_board_base_pic_program_vector(board->shared_pic_master, 0x20u);
            ibmpc_hardware_test_board_base_pic_bind_source(&source_irq,
                board->shared_pic_master, board->shared_pic_slave, 0u);
            ibmpc_hardware_board_base_pic_irq_source_assert(source_irq);
            failed = x86_core_base_machine_run(machine,
                    (x86_core_base_machine_run_budget){2u, 0u}, &result) != LIB_STATUS_OK ||
                result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT ||
                x86_core_base_machine_debug_capture_cpu_snapshot(machine,
                    X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &after) != LIB_STATUS_OK ||
                x86_core_base_machine_memory_read(machine,
                    after.ss.base + (lib_u16)after.esp,
                    &frame_ip, sizeof(frame_ip)) != LIB_STATUS_OK ||
                x86_core_base_machine_memory_read(machine,
                    after.ss.base + (lib_u16)after.esp + 4u,
                    &frame_flags, sizeof(frame_flags)) != LIB_STATUS_OK ||
                after.eip != 0x0101u ||
                after.eax != ((before.eax & 0xffff0000u) | 4u) ||
                after.ecx != before.ecx || after.edx != before.edx ||
                after.ebx != before.ebx || after.ebp != before.ebp ||
                after.esi != before.esi || after.edi != before.edi ||
                !ibmpc_hardware_test_board_base_support_instruction_segments_same(&before, &after) ||
                frame_ip != instruction_bytes ||
                (frame_flags & ~(X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_OF |
                    X86_CORE_BASE_CPU_DEBUG_EFLAGS_SF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_AF |
                    X86_CORE_BASE_CPU_DEBUG_EFLAGS_PF)) !=
                    ((before.eflags & ~(X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_OF |
                    X86_CORE_BASE_CPU_DEBUG_EFLAGS_SF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_AF |
                    X86_CORE_BASE_CPU_DEBUG_EFLAGS_PF | 0xfffc802au)) | 0x02u) ||
                (((frame_flags) & (X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF)) != 0u) ||
                (((frame_flags) & (X86_CORE_BASE_CPU_DEBUG_EFLAGS_OF)) != 0u) ||
                !(((ibmpc_hardware_test_board_base_pic_read(board->shared_pic_master, 0x0bu)) & (IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_ISR_IRQ(0u))) != 0u) ||
                (((ibmpc_hardware_test_board_base_pic_read(board->shared_pic_master, 0x0au)) & (IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_IRR_IRQ(0u))) != 0u);
            ibmpc_hardware_board_base_pic_irq_source_deassert(source_irq);
        }
        x86_core_base_machine_destroy(machine);
        if (failed) return 0;
    }
    return 1;
}

lib_i32 main(void)
{
    if (!ibmpc_hardware_test_board_base_imul_protected_source_limits()) {
        lib_c_fprintf(lib_c_stderr, "IMUL protected source limit failed\n");
        return 1;
    }
    if (!ibmpc_hardware_test_board_base_imul_irq_no_shadow()) {
        lib_c_fprintf(lib_c_stderr, "IMUL IRQ/no-shadow failed\n");
        return 1;
    }
    lib_c_printf("IMUL-IMM:OK\n");
    lib_c_printf("IMUL-IMMEDIATE-PROFILES:OK\n");
    return 0;
}
