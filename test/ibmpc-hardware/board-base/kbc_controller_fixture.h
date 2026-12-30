#ifndef IBMPC_HARDWARE_TEST_BOARD_BASE_KBC_CONTROLLER_FIXTURE_H
#define IBMPC_HARDWARE_TEST_BOARD_BASE_KBC_CONTROLLER_FIXTURE_H
#include "../board-at/kbc_fixture_interface.h"

static inline void ibmpc_hardware_test_board_base_kbc_initialize_pic(x86_core_base_machine_context *port)
{
    ibmpc_hardware_test_board_at_kbc_port_write(port, 0x0020u, 0x11u);
    ibmpc_hardware_test_board_at_kbc_port_write(port, 0x0021u, 0x08u);
    ibmpc_hardware_test_board_at_kbc_port_write(port, 0x0021u, 0x04u);
    ibmpc_hardware_test_board_at_kbc_port_write(port, 0x0021u, 0x01u);
    ibmpc_hardware_test_board_at_kbc_port_write(port, 0x00a0u, 0x11u);
    ibmpc_hardware_test_board_at_kbc_port_write(port, 0x00a1u, 0x70u);
    ibmpc_hardware_test_board_at_kbc_port_write(port, 0x00a1u, 0x02u);
    ibmpc_hardware_test_board_at_kbc_port_write(port, 0x00a1u, 0x01u);
}

lib_i32 ibmpc_hardware_test_board_base_kbc_board_cpu_reset_irq1(void);
#endif
