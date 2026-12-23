#ifndef RUNOS_PORTS_INTERFACE_H
#define RUNOS_PORTS_INTERFACE_H

#include "x86-nxvm/board-base/board_profile_interface.h"
#include "x86-nxvm/chips/uart16550/uart16550_interface.h"

/* A disconnected PC serial and printer port. The board profile owns
 * the clock and reset. No host device is opened. */
typedef struct runos_ports {
    x86_uart16550 *uart;
    x86_nxvm_board_pic_irq_source *irq;
    lib_u64 remaining;
    lib_bool active;
    lib_u8 data;
    lib_u8 control;
} runos_ports;

lib_status runos_ports_bind(runos_ports *ports, const x86_nxvm_board_profile_services *services);
void runos_ports_reset(runos_ports *ports);
void runos_ports_advance(runos_ports *ports, lib_u64 ticks);
void runos_ports_destroy(runos_ports *ports, x86_core_machine *core);

#endif
