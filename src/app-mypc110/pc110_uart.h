#ifndef MYPC110_UART_H
#define MYPC110_UART_H

#include "x86-core-base/machine/machine_interface.h"
#include "nxvm-hardware/board-base/pic_bus_interface.h"
#include "nxvm-hardware/chips/uart16550/uart16550_interface.h"

typedef struct mypc110_uart {
    nxvm_hardware_chips_uart16550_device *chip;
    nxvm_hardware_board_base_pic_irq_source *irq;
} mypc110_uart;

lib_status mypc110_uart_create(mypc110_uart *uart);
void mypc110_uart_destroy(mypc110_uart *uart);
lib_status mypc110_uart_bind_irq(mypc110_uart *uart,
    nxvm_hardware_board_base_pic_bus *master, nxvm_hardware_board_base_pic_bus *slave);
lib_status mypc110_uart_install_routes(x86_core_base_machine_context *machine, mypc110_uart *uart);
void mypc110_uart_reset(mypc110_uart *uart);
void mypc110_uart_advance(mypc110_uart *uart, lib_u64 ticks);

#endif
