#ifndef NXVM_HARDWARE_TEST_BOARD_BASE_KBC_CONTROLLER_FIXTURE_H
#define NXVM_HARDWARE_TEST_BOARD_BASE_KBC_CONTROLLER_FIXTURE_H
#include "../board-at/kbc_fixture_interface.h"

static inline void nxvm_hardware_test_board_base_kbc_initialize_pic(x86_core_base_machine_context *port)
{
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0020u, 0x11u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0021u, 0x08u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0021u, 0x04u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0021u, 0x01u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x00a0u, 0x11u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x00a1u, 0x70u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x00a1u, 0x02u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x00a1u, 0x01u);
}

lib_i32 nxvm_hardware_test_board_base_kbc_board_cpu_reset_irq1(void);
#endif
