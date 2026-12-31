#ifndef APP_PC110_UART_H
#define APP_PC110_UART_H

#include "x86-core-base/machine/machine_interface.h"
#include "ibmpc-hardware/board-base/pic_bus_interface.h"
#include "ibmpc-hardware/chips/uart16550/uart16550_interface.h"

typedef struct app_pc110_uart {
    ibmpc_hardware_chips_uart16550_device *chip;
    ibmpc_hardware_board_base_pic_irq_source *irq;
} app_pc110_uart;

lib_status app_pc110_uart_create(app_pc110_uart *uart);
void app_pc110_uart_destroy(app_pc110_uart *uart);
lib_status app_pc110_uart_bind_irq(app_pc110_uart *uart,
    ibmpc_hardware_board_base_pic_bus *master, ibmpc_hardware_board_base_pic_bus *slave);
lib_status app_pc110_uart_install_routes(x86_core_base_machine_context *machine, app_pc110_uart *uart);
void app_pc110_uart_reset(app_pc110_uart *uart);
void app_pc110_uart_advance(app_pc110_uart *uart, lib_u64 ticks);

#endif
