#include "lib/types/scalar_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/file_interface.h"
#include "pic_fixture.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "ibmpc-hardware/board-base/machine_board_state.h"
#include "board_board_fixture_interface.h"
#include "ibmpc-hardware/board-base/pic_bus_interface.h"
#include "support/instruction_fixture.h"

static lib_i32 ibmpc_hardware_test_board_base_gpr_push_pop_protected_fault(const lib_u8 *code, lib_u8 bytes,
    lib_u8 limit_segment, lib_u32 limit, lib_i32 expdown)
{
    ibmpc_hardware_test_board_base_support_instruction state;
    x86_core_base_machine_run_result result;
    x86_core_base_cpu_debug_cpu_snapshot before;
    x86_core_base_cpu_debug_cpu_snapshot after;
    lib_status fault_status;
    lib_u32 sentinel = 0xdeadbeefu;
    lib_u32 observed = 0u;
    lib_i32 failed = !ibmpc_hardware_test_board_base_support_instruction_prepare(X86_CORE_BASE_CPU_PROFILE_80386,
        &state);

    if (!failed)
        failed |= !ibmpc_hardware_test_board_base_support_instruction_boot_protected(&state, limit_segment, (lib_u16)limit, expdown);
    if (!failed)
    {
        failed |= ibmpc_hardware_test_board_base_support_instruction_seed(&state, 0x12348000u, 0xa1a23344u) != LIB_STATUS_OK;
        failed |= x86_core_base_machine_memory_write(state.machine, 0x3010u, &sentinel,
            sizeof(sentinel)) != LIB_STATUS_OK || x86_core_base_machine_memory_write(
            state.machine, 0x4010u, &sentinel, sizeof(sentinel)) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(state.machine, 0x47ffeu, &sentinel,
            sizeof(sentinel)) != LIB_STATUS_OK || x86_core_base_machine_memory_write(
            state.machine, 0x2000u, code, bytes) != LIB_STATUS_OK;
        failed |= x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
            X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &before) != LIB_STATUS_OK;
        fault_status = x86_core_base_machine_run(state.machine,
            (x86_core_base_machine_run_budget){1u, 0u}, &result);
        failed |= !ibmpc_hardware_test_board_base_machine_fixture_shutdown_wait(fault_status, &result);
        failed |= x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
            X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &after) != LIB_STATUS_OK;
        if (!failed)
            failed |= after.eip != 0u || after.eax != before.eax ||
            after.ecx != before.ecx || after.edx != before.edx ||
            after.ebx != before.ebx || after.esp != before.esp ||
            after.ebp != before.ebp || after.esi != before.esi ||
            after.edi != before.edi || after.eflags !=
            before.eflags || !ibmpc_hardware_test_board_base_support_instruction_segments_same(&before, &after) ||
            x86_core_base_machine_memory_inspect(state.machine, 0x3010u, (void *)lib_pointer_to_uptr(&(observed)),
            sizeof(observed)) != LIB_STATUS_OK || observed != sentinel ||
            x86_core_base_machine_memory_inspect(state.machine,
            0x4010u, (void *)lib_pointer_to_uptr(&(observed)), sizeof(observed)) !=
            LIB_STATUS_OK || observed != sentinel ||
            x86_core_base_machine_memory_inspect(state.machine,
            0x47ffeu, (void *)lib_pointer_to_uptr(&(observed)), sizeof(observed)) !=
            LIB_STATUS_OK || observed != sentinel;
    }
    x86_core_base_machine_destroy(state.machine);
    return !failed;
}

static lib_i32 ibmpc_hardware_test_board_base_gpr_push_pop_test_protected_faults(void)
{
    static const lib_u8 push[] = {0x50u};
    static const lib_u8 pop[] = {0x59u};
    static const lib_u8 push_source[] = {0xffu, 0x36u, 0x10u, 0x00u};
    static const lib_u8 pop_dest[] = {0x8fu, 0x06u, 0x10u, 0x00u};

    if (!ibmpc_hardware_test_board_base_gpr_push_pop_protected_fault(push, sizeof(push), 0u, 0xffffu,
        LIB_TRUE))
    {
        lib_c_printf("protected push\n");
        return 0;
    }
    if (!ibmpc_hardware_test_board_base_gpr_push_pop_protected_fault(pop, sizeof(pop), 0u, 0x7fffu,
        LIB_FALSE))
    {
        lib_c_printf("protected pop\n");
        return 0;
    }
    if (!ibmpc_hardware_test_board_base_gpr_push_pop_protected_fault(push_source, sizeof(push_source), 1u,
        0x0fu, LIB_FALSE))
    {
        lib_c_printf("protected push-source\n");
        return 0;
    }
    if (!ibmpc_hardware_test_board_base_gpr_push_pop_protected_fault(pop_dest, sizeof(pop_dest), 1u, 0x0fu,
        LIB_FALSE))
    {
        lib_c_printf("protected pop-dest\n");
        return 0;
    }
    return 1;
}

static lib_i32 ibmpc_hardware_test_board_base_gpr_push_pop_test_irq_no_shadow(void)
{
    static const lib_u8 push_reg[] = {0x50u, 0x90u};
    static const lib_u8 pop_reg[] = {0x59u, 0x90u};
    static const lib_u8 push_rm[] = {0xffu, 0xf0u, 0x90u};
    static const lib_u8 pop_rm[] = {0x8fu, 0x06u, 0x20u, 0x00u, 0x90u};
    static const lib_u8 halt = 0xf4u;
    const lib_u8 *codes[] = {push_reg, pop_reg, push_rm, pop_rm};
    const lib_u8 lengths[] = {1u, 1u, 2u, 4u};
    lib_u8 form;

    for (form = 0u; form != sizeof(codes) / sizeof(codes[0]); ++form)
    {
        ibmpc_hardware_test_board_base_support_instruction state;
        ibmpc_hardware_board_base_pic_irq_source *source = LIB_NULL;
        x86_core_base_machine_run_result result;
        x86_core_base_cpu_debug_cpu_snapshot before;
        x86_core_base_cpu_debug_cpu_snapshot after;
        lib_u16 vector_offset = 0x100u;
        lib_u16 vector_segment = 0u;
        lib_u16 frame_ip = 0u;
        lib_u16 image = 0xfaceu;
        lib_u16 source_word = 0x7788u;
        lib_u16 observed = 0u;
        lib_i32 failed = !ibmpc_hardware_test_board_base_support_instruction_prepare(X86_CORE_BASE_CPU_PROFILE_80386,
            &state);

        if (!failed)
        {
            failed |= ibmpc_hardware_test_board_base_support_instruction_seed(&state, 0x12348000u, form == 2u ? 0xa1a27788u : 0xa1a23344u) != LIB_STATUS_OK;
            if (form == 1u || form == 3u)
                failed |= x86_core_base_machine_memory_write(state.machine, 0x8000u,
                    &image, sizeof(image)) != LIB_STATUS_OK;
            failed |= x86_core_base_machine_memory_write(state.machine, 0x20u,
                &source_word, sizeof(source_word)) != LIB_STATUS_OK ||
                x86_core_base_machine_memory_write(state.machine, 0u, codes[form],
                lengths[form] + 1u) != LIB_STATUS_OK || x86_core_base_machine_memory_write(
                state.machine, 0x80u, &vector_offset, sizeof(vector_offset)) !=
                LIB_STATUS_OK || x86_core_base_machine_memory_write(state.machine, 0x82u,
                &vector_segment, sizeof(vector_segment)) != LIB_STATUS_OK ||
                x86_core_base_machine_memory_write(state.machine, 0x100u, &halt,
                sizeof(halt)) != LIB_STATUS_OK;
        }
        if (!failed)
        {
            lib_memory_set(&source, 0, sizeof(source));
            ibmpc_hardware_test_board_base_pic_program_vector(state.board->shared_pic_master, 0x20u);
            ibmpc_hardware_test_board_base_pic_bind_source(&source,
                state.board->shared_pic_master, state.board->shared_pic_slave,
                0u);
            ibmpc_hardware_board_base_pic_irq_source_assert(source);
            failed |= x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
            X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &before) != LIB_STATUS_OK;
            failed |= x86_core_base_machine_run(state.machine,
                (x86_core_base_machine_run_budget){2u, 0u}, &result) != LIB_STATUS_OK ||
                result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT;
            ibmpc_hardware_board_base_pic_irq_source_deassert(source);
            failed |= x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
            X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &after) != LIB_STATUS_OK;
            if (!failed)
                failed |= x86_core_base_machine_memory_inspect(state.machine,
                after.ss.base + (lib_u16)after.esp,
                (void *)lib_pointer_to_uptr(&(frame_ip)), sizeof(frame_ip)) != LIB_STATUS_OK ||
                after.eip != 0x101u || frame_ip != lengths[form] ||
                !(((ibmpc_hardware_test_board_base_pic_read(state.board->shared_pic_master, 0x0bu)) & (IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_ISR_IRQ(0u))) != 0u) || (((ibmpc_hardware_test_board_base_pic_read(state.board->shared_pic_master, 0x0au)) & (IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_IRR_IRQ(0u))) != 0u) ||
                after.eflags != (before.eflags & ~0x200u);
            if (!failed && (form == 0u || form == 2u))
            {
                lib_u16 expected = form == 0u ?
                    (lib_u16)before.eax : source_word;

                failed |= after.esp != 0x12347ff8u ||
                    x86_core_base_machine_memory_inspect(state.machine,
                    0x7ffeu, (void *)lib_pointer_to_uptr(&(observed)), sizeof(observed)) !=
                    LIB_STATUS_OK || observed != expected;
            }
            else if (!failed && form == 1u)
                failed |= after.ecx != 0xb1b2faceu ||
                    after.esp != 0x12347ffcu;
            else if (!failed)
            {
                failed |= after.esp != 0x12347ffcu ||
                    x86_core_base_machine_memory_inspect(state.machine,
                    0x20u, (void *)lib_pointer_to_uptr(&(observed)), sizeof(observed)) !=
                    LIB_STATUS_OK || observed != image;
            }
        }
        x86_core_base_machine_destroy(state.machine);
        if (failed)
            return 0;
    }
    return 1;
}

lib_i32 main(void)
{
    if (!ibmpc_hardware_test_board_base_gpr_push_pop_test_protected_faults())
    {
        lib_c_printf("GPR-PUSH-POP stage=protected\n");
        return 1;
    }
    if (!ibmpc_hardware_test_board_base_gpr_push_pop_test_irq_no_shadow())
    {
        lib_c_printf("GPR-PUSH-POP stage=irq\n");
        return 1;
    }
    lib_c_printf("GPR-PUSH-POP:OK\n");
    lib_c_printf("GPR-PUSH-POP-PROFILES:OK\n");
    lib_c_printf("GROUP5-PUSH-RM-PROFILES:OK\n");
    return 0;
}
