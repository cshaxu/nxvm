#ifndef NXVM_HARDWARE_CHIPS_UART16550_UART16550_INTERFACE_H
#define NXVM_HARDWARE_CHIPS_UART16550_UART16550_INTERFACE_H

#include "lib/types/scalar_interface.h"

typedef struct nxvm_hardware_chips_uart16550_device nxvm_hardware_chips_uart16550_device;

/* The board owns address decode, IRQ gating and the single guest clock.
 * This bounded model has no connected external serial endpoint. */
lib_status nxvm_hardware_chips_uart16550_create(lib_u32 ticks_per_second, lib_u32 input_clock_hz,
    nxvm_hardware_chips_uart16550_device **out_uart);
void nxvm_hardware_chips_uart16550_destroy(nxvm_hardware_chips_uart16550_device *uart);
void nxvm_hardware_chips_uart16550_reset(nxvm_hardware_chips_uart16550_device *uart);
lib_u8 nxvm_hardware_chips_uart16550_read(nxvm_hardware_chips_uart16550_device *uart, lib_u8 offset);
void nxvm_hardware_chips_uart16550_write(nxvm_hardware_chips_uart16550_device *uart, lib_u8 offset, lib_u8 value);
void nxvm_hardware_chips_uart16550_advance(nxvm_hardware_chips_uart16550_device *uart, lib_u64 ticks);
lib_bool nxvm_hardware_chips_uart16550_next_event(const nxvm_hardware_chips_uart16550_device *uart, lib_u64 *out_ticks);
lib_bool nxvm_hardware_chips_uart16550_irq(const nxvm_hardware_chips_uart16550_device *uart);
lib_bool nxvm_hardware_chips_uart16550_out2(const nxvm_hardware_chips_uart16550_device *uart);

#endif
