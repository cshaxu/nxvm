#ifndef IBMPC_HARDWARE_CHIPS_UART16550_UART16550_INTERFACE_H
#define IBMPC_HARDWARE_CHIPS_UART16550_UART16550_INTERFACE_H

#include "lib/types/scalar_interface.h"

typedef struct ibmpc_hardware_chips_uart16550_device ibmpc_hardware_chips_uart16550_device;

/* The board owns address decode, IRQ gating and the single guest clock.
 * This bounded model has no connected external serial endpoint. */
lib_status ibmpc_hardware_chips_uart16550_create(lib_u32 ticks_per_second, lib_u32 input_clock_hz,
    ibmpc_hardware_chips_uart16550_device **out_uart);
void ibmpc_hardware_chips_uart16550_destroy(ibmpc_hardware_chips_uart16550_device *uart);
void ibmpc_hardware_chips_uart16550_reset(ibmpc_hardware_chips_uart16550_device *uart);
lib_u8 ibmpc_hardware_chips_uart16550_read(ibmpc_hardware_chips_uart16550_device *uart, lib_u8 offset);
void ibmpc_hardware_chips_uart16550_write(ibmpc_hardware_chips_uart16550_device *uart, lib_u8 offset, lib_u8 value);
void ibmpc_hardware_chips_uart16550_advance(ibmpc_hardware_chips_uart16550_device *uart, lib_u64 ticks);
lib_bool ibmpc_hardware_chips_uart16550_next_event(const ibmpc_hardware_chips_uart16550_device *uart, lib_u64 *out_ticks);
lib_bool ibmpc_hardware_chips_uart16550_irq(const ibmpc_hardware_chips_uart16550_device *uart);
lib_bool ibmpc_hardware_chips_uart16550_out2(const ibmpc_hardware_chips_uart16550_device *uart);

#endif
