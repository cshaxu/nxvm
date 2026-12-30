#ifndef DLL_PC110_UART_H
#define DLL_PC110_UART_H

#include "x86-core-base/machine/machine_interface.h"
#include "ibmpc-hardware/board-base/pic_bus_interface.h"
#include "ibmpc-hardware/chips/uart16550/uart16550_interface.h"

typedef struct dll_pc110_uart {
    ibmpc_hardware_chips_uart16550_device *chip;
    ibmpc_hardware_board_base_pic_irq_source *irq;
} dll_pc110_uart;

lib_status dll_pc110_uart_create(dll_pc110_uart *uart);
void dll_pc110_uart_destroy(dll_pc110_uart *uart);
lib_status dll_pc110_uart_bind_irq(dll_pc110_uart *uart,
    ibmpc_hardware_board_base_pic_bus *master, ibmpc_hardware_board_base_pic_bus *slave);
lib_status dll_pc110_uart_install_routes(x86_core_base_machine_context *machine, dll_pc110_uart *uart);
void dll_pc110_uart_reset(dll_pc110_uart *uart);
void dll_pc110_uart_advance(dll_pc110_uart *uart, lib_u64 ticks);

#endif
