#ifndef APP_MYPC110_UART_H
#define APP_MYPC110_UART_H

#include "x86-core-base/machine/machine_interface.h"
#include "nxvm-hardware/board-base/pic_bus_interface.h"
#include "nxvm-hardware/chips/uart16550/uart16550_interface.h"

typedef struct app_mypc110_uart {
    nxvm_hardware_chips_uart16550_device *chip;
    nxvm_hardware_board_base_pic_irq_source *irq;
} app_mypc110_uart;

lib_status app_mypc110_uart_create(app_mypc110_uart *uart);
void app_mypc110_uart_destroy(app_mypc110_uart *uart);
lib_status app_mypc110_uart_bind_irq(app_mypc110_uart *uart,
    nxvm_hardware_board_base_pic_bus *master, nxvm_hardware_board_base_pic_bus *slave);
lib_status app_mypc110_uart_install_routes(x86_core_base_machine_context *machine, app_mypc110_uart *uart);
void app_mypc110_uart_reset(app_mypc110_uart *uart);
void app_mypc110_uart_advance(app_mypc110_uart *uart, lib_u64 ticks);

#endif
