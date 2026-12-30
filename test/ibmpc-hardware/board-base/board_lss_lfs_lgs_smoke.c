#include "lib/types/memory_interface.h"
#include "lib/types/file_interface.h"
#include "pic_fixture.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "ibmpc-hardware/board-base/machine_board_state.h"
#include "board_board_fixture_interface.h"
#include "ibmpc-hardware/board-base/pic_bus_interface.h"
#include "support/instruction_fixture.h"

static lib_i32 ibmpc_hardware_test_board_base_lfg_test_source_fault_atomicity(void)
{
    static const lib_u8 opcodes[] = { 0xb2u, 0xb4u, 0xb5u };
    lib_u8 opcode;

    for (opcode = 0u; opcode != sizeof(opcodes); ++opcode) {
        ibmpc_hardware_test_board_base_support_instruction state;
        x86_core_base_machine_run_result result = {0};
        x86_core_base_cpu_debug_cpu_snapshot before = {0};
        x86_core_base_cpu_debug_cpu_snapshot after = {0};
        lib_u8 code[] = { 0x0fu, opcodes[opcode], 0x06u, 0x00u, 0x10u };
        lib_i32 failed = !ibmpc_hardware_test_board_base_support_instruction_prepare_far_load(&state);

        if (!failed) {
            const lib_u8 limit[] = {0x01u,0x10u};
            failed |= x86_core_base_machine_memory_write(state.machine, 0x310u,
                limit, sizeof(limit)) != LIB_STATUS_OK;
            failed |= x86_core_base_machine_debug_patch_registers(state.machine,
                &(x86_core_base_cpu_debug_register_patch){
                    .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_DS) |
                        X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EAX) |
                        X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_SS) |
                        X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_FS) |
                        X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_GS) |
                        X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EFLAGS),
                    .values = { [X86_CORE_BASE_CPU_DEBUG_DS] = 0x10u,
                        [X86_CORE_BASE_CPU_DEBUG_EAX] = 0x55557777u,
                        [X86_CORE_BASE_CPU_DEBUG_SS] = 0x0018u,
                        [X86_CORE_BASE_CPU_DEBUG_FS] = 0x10u,
                        [X86_CORE_BASE_CPU_DEBUG_GS] = 0x18u,
                        [X86_CORE_BASE_CPU_DEBUG_EFLAGS] = 0x41u }
                }) != LIB_STATUS_OK;
            failed |= x86_core_base_machine_memory_write(state.machine, 0x2000u, code,
                    sizeof(code)) != LIB_STATUS_OK;

            failed |= x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
                X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &before) != LIB_STATUS_OK;
            failed |= !ibmpc_hardware_test_board_base_machine_fixture_shutdown_wait(x86_core_base_machine_run(
                    state.machine, (x86_core_base_machine_run_budget){ 1u, 0u }, &result),
                &result);
            failed |= x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
                X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &after) != LIB_STATUS_OK;
            if (!failed) failed |= after.eip != before.eip || after.eax != before.eax ||
                after.eflags != before.eflags ||
                (opcode == 0u ? after.ss.selector : opcode == 1u ?
                    after.fs.selector : after.gs.selector) !=
                    (opcode == 0u ? before.ss.selector : opcode == 1u ?
                        before.fs.selector : before.gs.selector);
        }
        if (failed)
            lib_c_printf("LFG source-fault op=%02x reason=%d detail=%08x eip=%08x/%08x eax=%08x/%08x flags=%08x/%08x\n",
                opcodes[opcode], result.reason, result.detail, before.eip, after.eip,
                before.eax, after.eax, before.eflags, after.eflags);
        x86_core_base_machine_destroy(state.machine);
        if (failed)
            return 0;
    }
    return 1;
}

static lib_i32 ibmpc_hardware_test_board_base_lfg_test_irq_no_shadow(void)
{
    static const lib_u8 opcodes[] = { 0xb2u, 0xb4u, 0xb5u };
    static const lib_u8 pointer[] = { 0x44u, 0x33u, 0x00u, 0x00u };
    static const lib_u8 hlt = 0xf4u;
    lib_u8 opcode;

    for (opcode = 0u; opcode != sizeof(opcodes); ++opcode) {
        ibmpc_hardware_test_board_base_support_instruction state;
        ibmpc_hardware_board_base_pic_irq_source *source = LIB_NULL;
        x86_core_base_machine_run_result result;
        x86_core_base_cpu_debug_cpu_snapshot after = {0};
        lib_u8 code[] = { 0x0fu, opcodes[opcode], 0x06u, 0x00u, 0x10u, 0x90u };
        lib_u16 vector_offset = 0x0100u;
        lib_u16 vector_segment = 0u;
        lib_u16 frame_ip = 0u;
        lib_i32 failed = !ibmpc_hardware_test_board_base_support_instruction_prepare(X86_CORE_BASE_CPU_PROFILE_80386, &state);

        if (!failed) {
            failed |= x86_core_base_machine_memory_write(state.machine, 0x1000u, pointer,
                    sizeof(pointer)) != LIB_STATUS_OK ||
                x86_core_base_machine_memory_write(state.machine, 0u, code,
                    sizeof(code)) != LIB_STATUS_OK ||
                x86_core_base_machine_memory_write(state.machine, 0x20u * 4u,
                    &vector_offset, sizeof(vector_offset)) != LIB_STATUS_OK ||
                x86_core_base_machine_memory_write(state.machine, 0x20u * 4u + 2u,
                    &vector_segment, sizeof(vector_segment)) != LIB_STATUS_OK ||
                x86_core_base_machine_memory_write(state.machine, 0x0100u, &hlt,
                    sizeof(hlt)) != LIB_STATUS_OK;
        }
        if (!failed) {
            failed |= x86_core_base_machine_debug_patch_registers(state.machine,
                &(x86_core_base_cpu_debug_register_patch){
                    .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EFLAGS),
                    .values = { [X86_CORE_BASE_CPU_DEBUG_EFLAGS] = 0x200u }
                }) != LIB_STATUS_OK;
            lib_memory_set(&source, 0, sizeof(source));
            ibmpc_hardware_test_board_base_pic_program_vector(state.board->shared_pic_master, 0x20u);
            ibmpc_hardware_test_board_base_pic_bind_source(&source,
                state.board->shared_pic_master, state.board->shared_pic_slave, 0u);
            ibmpc_hardware_board_base_pic_irq_source_assert(source);
            failed |= x86_core_base_machine_run(state.machine,
                    (x86_core_base_machine_run_budget){ 2u, 0u }, &result) != LIB_STATUS_OK ||
                result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT;
            ibmpc_hardware_board_base_pic_irq_source_deassert(source);
            failed |= x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
                X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &after) != LIB_STATUS_OK;
            if (!failed) failed |= x86_core_base_machine_memory_read(state.machine,
                    after.ss.base + (lib_u16)after.esp,
                    (void *)&frame_ip, sizeof(frame_ip)) != LIB_STATUS_OK ||
                after.eip != 0x0101u || !(((ibmpc_hardware_test_board_base_pic_read(state.board->shared_pic_master, 0x0bu)) & (IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_ISR_IRQ(0u))) != 0u) ||
                (((ibmpc_hardware_test_board_base_pic_read(state.board->shared_pic_master, 0x0au)) & (IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_IRR_IRQ(0u))) != 0u) || frame_ip != 5u;
        }
        if (failed && state.board != LIB_NULL)
            lib_c_printf("LFG irq op=%02x eip=%08x esp=%08x irr=%02x isr=%02x frame=%04x\n",
                opcodes[opcode], after.eip, after.esp,
                ibmpc_hardware_test_board_base_pic_read(state.board->shared_pic_master, 0x0au),
                ibmpc_hardware_test_board_base_pic_read(state.board->shared_pic_master, 0x0bu), frame_ip);
        x86_core_base_machine_destroy(state.machine);
        if (failed)
            return 0;
    }
    return 1;
}

lib_i32 main(void)
{
    if (!ibmpc_hardware_test_board_base_lfg_test_source_fault_atomicity() ||
        !ibmpc_hardware_test_board_base_lfg_test_irq_no_shadow()) return 1;
    lib_c_printf("LSS_LFS_LGS-BOARD:OK\n");
    return 0;
}
