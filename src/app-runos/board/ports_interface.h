#ifndef APP_RUNOS_BOARD_PORTS_INTERFACE_H
#define APP_RUNOS_BOARD_PORTS_INTERFACE_H

#include "nxvm-hardware/board-base/board_profile_interface.h"
#include "nxvm-hardware/chips/uart16550/uart16550_interface.h"

/* A disconnected PC serial and printer port. The board profile owns
 * the clock and reset. No host device is opened. */
typedef struct app_runos_board_ports {
    nxvm_hardware_chips_uart16550_device *uart;
    nxvm_hardware_board_base_pic_irq_source *irq;
    lib_u64 remaining;
    lib_bool active;
    lib_u8 data;
    lib_u8 control;
} app_runos_board_ports;

lib_status app_runos_board_ports_bind(app_runos_board_ports *ports, const nxvm_hardware_board_base_profile_services *services);
void app_runos_board_ports_reset(app_runos_board_ports *ports);
void app_runos_board_ports_advance(app_runos_board_ports *ports, lib_u64 ticks);
void app_runos_board_ports_destroy(app_runos_board_ports *ports, x86_core_base_machine_context *core);

#endif
