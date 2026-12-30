#include "lib/types/memory_interface.h"
#include "lib/types/file_interface.h"
#include "pic_fixture.h"
#include "ibmpc-hardware/board-base/machine_board_state.h"
#include "board_board_fixture_interface.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "support/instruction_fixture.h"

static lib_i32 ibmpc_hardware_test_board_base_prefix_attributes_test_irq_no_shadow(void)
{
    static const lib_u8 code[] = {
        0x3eu, 0x8au, 0x06u, 0x00u, 0x10u, 0x90u
    };
    static const lib_u8 hlt[] = { 0xf4u };
    const x86_core_base_cpu_debug_register_patch registers = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EAX) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EFLAGS),
        .values = {
            [X86_CORE_BASE_CPU_DEBUG_EAX] = 0xaabbcc00u,
            [X86_CORE_BASE_CPU_DEBUG_EFLAGS] = 0x202u
        }
    };
    ibmpc_hardware_test_board_base_support_instruction state;
    ibmpc_hardware_board_base_pic_irq_source *source = LIB_NULL;
    x86_core_base_machine_run_result result;
    x86_core_base_cpu_debug_cpu_snapshot after = {0};
    lib_u16 vector_offset = 0x0100u;
    lib_u16 vector_segment = 0u;
    lib_u16 frame_ip = 0u;
    lib_u8 image = 0x6du;
    lib_i32 failed = !ibmpc_hardware_test_board_base_support_instruction_prepare(X86_CORE_BASE_CPU_PROFILE_80386, &state);

    if (!failed) {
        failed |= x86_core_base_machine_memory_write(state.machine, 0x1000u, &image,
            sizeof(image)) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(state.machine, 0x0080u,
                &vector_offset, sizeof(vector_offset)) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(state.machine, 0x0082u,
                &vector_segment, sizeof(vector_segment)) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(state.machine, 0x0100u, hlt,
                sizeof(hlt)) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(state.machine, 0u, code,
                sizeof(code)) != LIB_STATUS_OK ||
            x86_core_base_machine_debug_patch_registers(state.machine,
                &registers) != LIB_STATUS_OK;
    }
    if (!failed) {
        lib_memory_set(&source, 0, sizeof(source));
        ibmpc_hardware_test_board_base_pic_program_vector(state.board->shared_pic_master, 0x20u);
        ibmpc_hardware_test_board_base_pic_bind_source(&source,
            state.board->shared_pic_master,
            state.board->shared_pic_slave, 0u);
        ibmpc_hardware_board_base_pic_irq_source_assert(source);
        failed |= x86_core_base_machine_run(state.machine,
            (x86_core_base_machine_run_budget){ 2u, 0u }, &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT ||
            x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
                X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &after) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_read(state.machine,
                after.ss.base + (lib_u16)after.esp, &frame_ip,
                sizeof(frame_ip)) != LIB_STATUS_OK ||
            after.eip != 0x0101u || frame_ip != 5u ||
            (after.eax & 0xffu) != image ||
            !(((ibmpc_hardware_test_board_base_pic_read(state.board->shared_pic_master, 0x0bu)) & (IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_ISR_IRQ(0u))) != 0u) ||
            (((ibmpc_hardware_test_board_base_pic_read(state.board->shared_pic_master, 0x0au)) & (IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_IRR_IRQ(0u))) != 0u);
        ibmpc_hardware_board_base_pic_irq_source_deassert(source);
    }
    x86_core_base_machine_destroy(state.machine);
    return !failed;
}

lib_i32 main(void)
{
    if (!ibmpc_hardware_test_board_base_prefix_attributes_test_irq_no_shadow()) {
        lib_c_fprintf(lib_c_stderr, "prefix IRQ failed\n");
        return 1;
    }
    lib_c_printf("PREFIX-ATTRIBUTES:OK\n");
    lib_c_printf("SHARED-PREFIX-PROFILES:OK\n");
    return 0;
}
