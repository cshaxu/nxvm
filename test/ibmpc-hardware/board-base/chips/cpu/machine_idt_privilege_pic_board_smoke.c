#include "lib/types/scalar_interface.h"
#include "lib/types/file_interface.h"
#include "../../composition/support/protected_16_bootstrap_fixture.h"
#include "../../pic_fixture.h"
#include "ibmpc-hardware/board-base/machine_board_state.h"

/* Enter CPL 3 with guest LTR/IRET, then deliver the board's real PIC IRQ.
 * All CPU observations are copied through the public Machine contract. */
int main(void)
{
    static const lib_u8 user_descriptor[] = {
        0xffu,0xffu,0,0x30u,0,0xfau,0x40u,0
    };
    static const lib_u8 user_stack_descriptor[] = {
        0xffu,0xffu,0,0,0,0xf2u,0xcfu,0
    };
    static const lib_u8 user_code = 0x90u;
    static const lib_u8 handler = 0xf4u;
    static const lib_u32 esp0 = 0x9000u;
    ibmpc_hardware_test_board_base_composition_support_protected_16_machine state = {0};
    ibmpc_hardware_board_base_pic_irq_source *irq = LIB_NULL;
    x86_core_base_machine_run_result result = {0};
    x86_core_base_cpu_debug_cpu_snapshot after = {0};
    lib_bool failed = !IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_32_PREPARE(&state);

    if (!failed) {
        failed = !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_16_GDT_BASE + 24u,
                user_descriptor, sizeof(user_descriptor)) ||
            !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_16_GDT_BASE + 32u,
                user_stack_descriptor, sizeof(user_stack_descriptor)) ||
            !ibmpc_hardware_test_board_base_composition_support_protected_32_enter_user(&state) ||
            !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state, 0x0504u, &esp0, sizeof(esp0)) ||
            !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state, 0x3000u, &user_code, sizeof(user_code)) ||
            !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_16_CODE_BASE + 0x100u,
                &handler, sizeof(handler)) ||
            !ibmpc_hardware_test_board_base_composition_support_protected_16_install_gate(&state, 0x30u, 0x100u, 8u,
                IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_INTERRUPT_GATE_32, 0u, LIB_TRUE) ||
            x86_core_base_machine_debug_write_register(state.machine,
                X86_CORE_BASE_CPU_DEBUG_EIP, 0u) != LIB_STATUS_OK ||
            x86_core_base_machine_debug_write_register(state.machine,
                X86_CORE_BASE_CPU_DEBUG_ESP, 0x8800u) != LIB_STATUS_OK;
    }
    if (!failed) {
        ibmpc_hardware_test_board_base_pic_program_vector(state.board->shared_pic_master, 0x30u);
        failed = ibmpc_hardware_board_base_pic_irq_source_bind(&irq,
            state.board->shared_pic_master, state.board->shared_pic_slave,
            0u) != LIB_STATUS_OK;
    }
    if (!failed) {
        ibmpc_hardware_board_base_pic_irq_source_assert(irq);
        failed = x86_core_base_machine_run(state.machine,
                (x86_core_base_machine_run_budget){2u,0u}, &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT ||
            !ibmpc_hardware_test_board_base_composition_support_protected_16_snapshot(&state, &after) ||
            after.cs.selector != 0x0008u || after.cs.dpl != 0u ||
            after.ss.selector != 0x0010u || after.esp != 0x00008fecu ||
            (after.eflags & X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF) != 0u ||
            (ibmpc_hardware_test_board_base_pic_read(state.board->shared_pic_master, 0x0bu) & 1u) == 0u ||
            (ibmpc_hardware_test_board_base_pic_read(state.board->shared_pic_master, 0x0au) & 1u) != 0u;
        ibmpc_hardware_board_base_pic_irq_source_deassert(irq);
    }
    ibmpc_hardware_test_board_base_composition_support_protected_16_destroy(&state);
    if (failed) return 1;
    lib_c_printf("%s\n", "M5::IDT-PRIVILEGE-ENTRY:PIC:OK");
    return 0;
}
