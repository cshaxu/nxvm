#include "lib/types/scalar_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/file_interface.h"
#include "pic_fixture.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "ibmpc-hardware/board-base/machine_board_state.h"
#include "board_board_fixture_interface.h"
#include "ibmpc-hardware/board-base/pic_bus_interface.h"
#include "support/instruction_fixture.h"

static lib_i32 ibmpc_hardware_test_board_base_pusha_popa_read_image(ibmpc_hardware_test_board_base_support_instruction *state, lib_u32 address,
    lib_u8 width, lib_u32 *value)
{
    *value = 0u;
    return x86_core_base_machine_memory_inspect(state->machine,
        address, (void *)lib_pointer_to_uptr(&(*value)), width) == LIB_STATUS_OK;
}

static lib_i32 ibmpc_hardware_test_board_base_pusha_popa_expect_push_image(ibmpc_hardware_test_board_base_support_instruction *state,
    const x86_core_base_cpu_debug_cpu_snapshot *before, lib_u32 stack, lib_u8 width)
{
    const lib_u32 expected[] = {
        before->edi, before->esi, before->ebp,
        width == 2u ? (lib_u16)before->esp : before->esp,
        before->ebx, before->edx, before->ecx, before->eax
    };
    lib_u8 slot;

    for (slot = 0u; slot != sizeof(expected) / sizeof(expected[0]); ++slot)
    {
        lib_u32 image;

        if (!ibmpc_hardware_test_board_base_pusha_popa_read_image(state, stack + slot * width, width, &image) ||
            image != (width == 2u ? (expected[slot] & 0xffffu) : expected[slot]))
            return 0;
    }
    return 1;
}

static lib_i32 ibmpc_hardware_test_board_base_pusha_popa_test_protected_pusha_limit(void)
{
    static const lib_u8 code[] = {0x60u};
    ibmpc_hardware_test_board_base_support_instruction state;
    x86_core_base_cpu_debug_cpu_snapshot before;
    x86_core_base_cpu_debug_cpu_snapshot after;
    x86_core_base_machine_run_result result;
    lib_u16 expected[] = {0xa001u, 0xa002u, 0xa003u, 0xa004u, 0xa005u};
    lib_u8 slot;
    lib_i32 failed = !ibmpc_hardware_test_board_base_support_instruction_prepare(X86_CORE_BASE_CPU_PROFILE_80386, &state);

    if (!failed)
        failed |= !ibmpc_hardware_test_board_base_support_instruction_boot_protected(&state, 0u, 0x18u, LIB_TRUE);
    if (!failed)
    {
        failed |= ibmpc_hardware_test_board_base_support_instruction_seed(&state, 0x12340022u, 0xa1a23344u) != LIB_STATUS_OK;
        failed |= x86_core_base_machine_memory_write(state.machine, 0x4018u, expected,
            sizeof(expected)) != LIB_STATUS_OK || x86_core_base_machine_memory_write(
            state.machine, 0x2000u, code, sizeof(code)) != LIB_STATUS_OK;
        failed |= x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
            X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &before) != LIB_STATUS_OK;
        failed |= !ibmpc_hardware_test_board_base_machine_fixture_shutdown_wait(x86_core_base_machine_run(
            state.machine, (x86_core_base_machine_run_budget){1u, 0u}, &result), &result);
        failed |= x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
            X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &after) != LIB_STATUS_OK;
        if (!failed)
            failed |= after.eip != 0u || after.eax != before.eax ||
            after.ecx != before.ecx || after.edx != before.edx ||
            after.ebx != before.ebx || after.ebp != before.ebp ||
            after.esi != before.esi || after.edi != before.edi ||
            after.eflags != before.eflags || after.esp != before.esp ||
            !ibmpc_hardware_test_board_base_support_instruction_segments_same(&before, &after);
        for (slot = 0u; !failed && slot != sizeof(expected) / sizeof(expected[0]); ++slot)
        {
            lib_u32 value;

            failed |= !ibmpc_hardware_test_board_base_pusha_popa_read_image(&state, 0x4018u + slot * 2u, 2u,
                &value) || value != expected[slot];
        }
    }
    x86_core_base_machine_destroy(state.machine);
    return !failed;
}

static lib_i32 ibmpc_hardware_test_board_base_pusha_popa_test_protected_popa_limit(void)
{
    static const lib_u8 code[] = {0x61u};
    static const lib_u16 image[] = {0x1111u, 0x2222u, 0x3333u, 0x4444u,
        0x5555u, 0x6666u, 0x7777u, 0x8888u};
    ibmpc_hardware_test_board_base_support_instruction state;
    x86_core_base_cpu_debug_cpu_snapshot before;
    x86_core_base_cpu_debug_cpu_snapshot after;
    x86_core_base_machine_run_result result;
    lib_u8 slot;
    lib_i32 failed = !ibmpc_hardware_test_board_base_support_instruction_prepare(X86_CORE_BASE_CPU_PROFILE_80386, &state);

    if (!failed)
        failed |= !ibmpc_hardware_test_board_base_support_instruction_boot_protected(&state, 0u, 0x1fu, LIB_FALSE);
    if (!failed)
    {
        failed |= ibmpc_hardware_test_board_base_support_instruction_seed(&state, 0x12340018u, 0xa1a23344u) != LIB_STATUS_OK;
        failed |= x86_core_base_machine_memory_write(state.machine, 0x4018u, image,
            sizeof(image)) != LIB_STATUS_OK || x86_core_base_machine_memory_write(
            state.machine, 0x2000u, code, sizeof(code)) != LIB_STATUS_OK;
        failed |= x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
            X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &before) != LIB_STATUS_OK;
        failed |= !ibmpc_hardware_test_board_base_machine_fixture_shutdown_wait(x86_core_base_machine_run(
            state.machine, (x86_core_base_machine_run_budget){1u, 0u}, &result), &result);
        failed |= x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
            X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &after) != LIB_STATUS_OK;
        if (!failed)
            failed |= after.eip != 0u || after.eax != before.eax ||
            after.ecx != before.ecx || after.edx != before.edx ||
            after.ebx != before.ebx || after.esp != before.esp ||
            after.ebp != before.ebp || after.esi != before.esi ||
            after.edi != before.edi ||
            after.eflags != before.eflags || !ibmpc_hardware_test_board_base_support_instruction_segments_same(
            &before, &after);
        for (slot = 0u; !failed && slot != sizeof(image) / sizeof(image[0]); ++slot)
        {
            lib_u32 value;

            failed |= !ibmpc_hardware_test_board_base_pusha_popa_read_image(&state, 0x4018u + slot * 2u, 2u,
                &value) || value != image[slot];
        }
    }
    x86_core_base_machine_destroy(state.machine);
    return !failed;
}

static lib_i32 ibmpc_hardware_test_board_base_pusha_popa_test_irq_no_shadow(void)
{
    static const lib_u8 codes[][2] = {{0x60u, 0x90u}, {0x61u, 0x90u}};
    static const lib_u8 halt = 0xf4u;
    lib_u8 form;

    for (form = 0u; form != 2u; ++form)
    {
        ibmpc_hardware_test_board_base_support_instruction state;
        ibmpc_hardware_board_base_pic_irq_source *source = LIB_NULL;
        x86_core_base_machine_run_result result;
        x86_core_base_cpu_debug_cpu_snapshot before;
        x86_core_base_cpu_debug_cpu_snapshot after;
        lib_u16 offset = 0x100u;
        lib_u16 segment = 0u;
        lib_u16 frame_ip = 0u;
        lib_u16 image[] = {0x1111u, 0x2222u, 0x3333u, 0x4444u,
            0x5555u, 0x6666u, 0x7777u, 0x8888u};
        lib_i32 failed = !ibmpc_hardware_test_board_base_support_instruction_prepare(X86_CORE_BASE_CPU_PROFILE_80386,
            &state);

        if (!failed)
        {
            failed |= ibmpc_hardware_test_board_base_support_instruction_seed(&state, 0x12348000u, 0xa1a23344u) != LIB_STATUS_OK;
            if (form != 0u)
                failed |= x86_core_base_machine_memory_write(state.machine, 0x8000u, image,
                    sizeof(image)) != LIB_STATUS_OK;
            failed |= x86_core_base_machine_memory_write(state.machine, 0u, codes[form],
                sizeof(codes[form])) != LIB_STATUS_OK || x86_core_base_machine_memory_write(
                state.machine, 0x80u, &offset, sizeof(offset)) != LIB_STATUS_OK ||
                x86_core_base_machine_memory_write(state.machine, 0x82u, &segment,
                sizeof(segment)) != LIB_STATUS_OK || x86_core_base_machine_memory_write(
                state.machine, 0x100u, &halt, sizeof(halt)) != LIB_STATUS_OK;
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
                after.eip != 0x101u || frame_ip != 1u || !(((ibmpc_hardware_test_board_base_pic_read(state.board->shared_pic_master, 0x0bu)) & (IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_ISR_IRQ(0u))) != 0u) ||
                (((ibmpc_hardware_test_board_base_pic_read(state.board->shared_pic_master, 0x0au)) & (IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_IRR_IRQ(0u))) != 0u);
            if (!failed && form == 0u)
            {
                failed |= after.esp != 0x12347feau || !ibmpc_hardware_test_board_base_pusha_popa_expect_push_image(
                    &state, &before, 0x7ff0u, 2u);
            }
            else if (!failed)
            {
                failed |= after.eax != 0xa1a28888u || after.ecx !=
                    0xb1b27777u || after.edx != 0xc1c26666u || after.ebx !=
                    0xd1d25555u || after.ebp != 0xe1e23333u || after.esi !=
                    0xf1f22222u || after.edi != 0x11221111u || after.esp !=
                    0x1234800au;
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
    if (!ibmpc_hardware_test_board_base_pusha_popa_test_protected_pusha_limit())
    {
        lib_c_printf("PUSHA-POPA stage=protected-pusha\n");
        return 1;
    }
    if (!ibmpc_hardware_test_board_base_pusha_popa_test_protected_popa_limit())
    {
        lib_c_printf("PUSHA-POPA stage=protected-popa\n");
        return 1;
    }
    if (!ibmpc_hardware_test_board_base_pusha_popa_test_irq_no_shadow())
    {
        lib_c_printf("PUSHA-POPA stage=irq\n");
        return 1;
    }
    lib_c_printf("PUSHA-POPA:OK\n");
    lib_c_printf("PUSHA-POPA-PROFILES:OK\n");
    return 0;
}
