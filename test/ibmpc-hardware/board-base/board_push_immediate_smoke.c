#include "lib/types/scalar_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/file_interface.h"
#include "pic_fixture.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "ibmpc-hardware/board-base/machine_board_state.h"
#include "board_board_fixture_interface.h"
#include "ibmpc-hardware/board-base/pic_bus_interface.h"
#include "support/instruction_fixture.h"

static lib_i32 ibmpc_hardware_test_board_base_push_immediate_test_protected(void)
{
    static const lib_u8 codes[][6] = {{0x68u,0x34u,0x12u},
        {0x66u,0x6au,0x80u}};
    static const lib_u8 bytes[] = {3u,3u};
    lib_u8 form;

    for (form = 0u; form != 2u; ++form)
    {
        ibmpc_hardware_test_board_base_support_instruction state;
        x86_core_base_machine_run_result result;
        x86_core_base_cpu_debug_cpu_snapshot before;
        x86_core_base_cpu_debug_cpu_snapshot after;
        lib_u32 sentinel = 0xdeadbeefu;
        lib_u32 observed = 0u;
        lib_i32 failed = !ibmpc_hardware_test_board_base_support_instruction_prepare(X86_CORE_BASE_CPU_PROFILE_80386,
            &state);

        if (!failed)
            failed |= !ibmpc_hardware_test_board_base_support_instruction_boot_protected(&state, 0u, 0xffffu, LIB_TRUE);
        if (!failed)
        {
            lib_u32 stack = form == 0u ? 0xbffeu : 0xbffcu;
            lib_u8 width = form == 0u ? 2u : 4u;

            failed |= ibmpc_hardware_test_board_base_support_instruction_seed(&state, 0x12348000u, 0xa1a23344u) != LIB_STATUS_OK;
            failed |= x86_core_base_machine_memory_write(state.machine, stack, &sentinel,
                width) != LIB_STATUS_OK || x86_core_base_machine_memory_write(
                state.machine, 0x2000u, codes[form], bytes[form]) != LIB_STATUS_OK;
            failed |= x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
            X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &before) != LIB_STATUS_OK;
            failed |= !ibmpc_hardware_test_board_base_machine_fixture_shutdown_wait(x86_core_base_machine_run(
                state.machine, (x86_core_base_machine_run_budget){1u,0u}, &result),
                &result);
            failed |= x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
            X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &after) != LIB_STATUS_OK;
            if (!failed)
                failed |= after.eip != 0u || after.eax != before.eax ||
                after.ecx != before.ecx || after.edx != before.edx ||
                after.ebx != before.ebx || after.esp != before.esp ||
                after.ebp != before.ebp || after.esi != before.esi ||
                after.edi != before.edi || after.eflags !=
            before.eflags || !ibmpc_hardware_test_board_base_support_instruction_segments_same(&before, &after) ||
            x86_core_base_machine_memory_inspect(state.machine,
            stack, (void *)lib_pointer_to_uptr(&(observed)), width) != LIB_STATUS_OK ||
            observed != (width == 2u ? (sentinel & 0xffffu) : sentinel);
        }
        x86_core_base_machine_destroy(state.machine);
        if (failed)
            return 0;
    }
    return 1;
}

static lib_i32 ibmpc_hardware_test_board_base_push_immediate_test_irq(void)
{
    static const lib_u8 codes[][5] = {{0x68u,0x34u,0x12u,0x90u},
        {0x6au,0x80u,0x90u}};
    static const lib_u8 length[] = {3u,2u};
    static const lib_u8 halt = 0xf4u;
    lib_u8 form;

    for (form = 0u; form != 2u; ++form)
    {
        ibmpc_hardware_test_board_base_support_instruction state;
        ibmpc_hardware_board_base_pic_irq_source *source = LIB_NULL;
        x86_core_base_machine_run_result result;
        x86_core_base_cpu_debug_cpu_snapshot after;
        lib_u16 offset = 0x100u;
        lib_u16 segment = 0u;
        lib_u16 frame_ip = 0u;
        lib_u16 value = 0u;
        lib_i32 failed = !ibmpc_hardware_test_board_base_support_instruction_prepare(X86_CORE_BASE_CPU_PROFILE_80386,
            &state);

        if (!failed)
        {
            failed |= ibmpc_hardware_test_board_base_support_instruction_seed(&state, 0x12348000u, 0xa1a23344u) != LIB_STATUS_OK;
            failed |= x86_core_base_machine_memory_write(state.machine, 0u, codes[form],
                length[form] + 1u) != LIB_STATUS_OK || x86_core_base_machine_memory_write(
                state.machine, 0x80u, &offset, 2u) != LIB_STATUS_OK ||
                x86_core_base_machine_memory_write(state.machine, 0x82u, &segment, 2u) !=
                LIB_STATUS_OK || x86_core_base_machine_memory_write(state.machine, 0x100u,
                &halt, 1u) != LIB_STATUS_OK;
        }
        if (!failed)
        {
            lib_memory_set(&source, 0, sizeof(source));
            ibmpc_hardware_test_board_base_pic_program_vector(state.board->shared_pic_master, 0x20u);
            ibmpc_hardware_test_board_base_pic_bind_source(&source, state.board->shared_pic_master,
                state.board->shared_pic_slave, 0u);
            ibmpc_hardware_board_base_pic_irq_source_assert(source);
            failed |= x86_core_base_machine_run(state.machine,
                (x86_core_base_machine_run_budget){2u,0u}, &result) != LIB_STATUS_OK ||
                result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT;
            ibmpc_hardware_board_base_pic_irq_source_deassert(source);
            failed |= x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
            X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &after) != LIB_STATUS_OK;
            if (!failed)
                failed |= x86_core_base_machine_memory_inspect(state.machine,
                after.ss.base + (lib_u16)after.esp,
                (void *)lib_pointer_to_uptr(&(frame_ip)), 2u) != LIB_STATUS_OK ||
                after.eip != 0x101u || frame_ip != length[form] ||
                !(((ibmpc_hardware_test_board_base_pic_read(state.board->shared_pic_master, 0x0bu)) & (IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_ISR_IRQ(0u))) != 0u) || (((ibmpc_hardware_test_board_base_pic_read(state.board->shared_pic_master, 0x0au)) & (IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_IRR_IRQ(0u))) != 0u) || after.esp != 0x12347ff8u ||
                x86_core_base_machine_memory_inspect(state.machine,
                0x7ffeu, (void *)lib_pointer_to_uptr(&(value)), 2u) != LIB_STATUS_OK ||
                value != (form == 0u ? 0x1234u : 0xff80u);
        }
        x86_core_base_machine_destroy(state.machine);
        if (failed)
            return 0;
    }
    return 1;
}

lib_i32 main(void)
{
    if (!ibmpc_hardware_test_board_base_push_immediate_test_protected())
    {
        lib_c_printf("PUSH-IMMEDIATE stage=protected\n");
        return 1;
    }
    if (!ibmpc_hardware_test_board_base_push_immediate_test_irq())
    {
        lib_c_printf("PUSH-IMMEDIATE stage=irq\n");
        return 1;
    }
    lib_c_printf("PUSH-IMMEDIATE:OK\n");
    return 0;
}
