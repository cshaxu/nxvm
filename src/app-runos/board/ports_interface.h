#ifndef RUNOS_PORTS_INTERFACE_H
#define RUNOS_PORTS_INTERFACE_H

#include "nxvm-hardware/board-base/board_profile_interface.h"
#include "nxvm-hardware/chips/uart16550/uart16550_interface.h"

/* A disconnected PC serial and printer port. The board profile owns
 * the clock and reset. No host device is opened. */
typedef struct runos_ports {
    nxvm_hardware_chips_uart16550_device *uart;
    nxvm_hardware_board_base_pic_irq_source *irq;
    lib_u64 remaining;
    lib_bool active;
    lib_u8 data;
    lib_u8 control;
} runos_ports;

lib_status runos_ports_bind(runos_ports *ports, const nxvm_hardware_board_base_profile_services *services);
void runos_ports_reset(runos_ports *ports);
void runos_ports_advance(runos_ports *ports, lib_u64 ticks);
void runos_ports_destroy(runos_ports *ports, x86_core_base_machine_context *core);

#endif
