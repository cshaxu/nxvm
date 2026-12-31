#ifndef APP_RUNOS_BOARD_PORTS_INTERFACE_H
#define APP_RUNOS_BOARD_PORTS_INTERFACE_H

#include "ibmpc-hardware/board-base/board_profile_interface.h"
#include "ibmpc-hardware/chips/uart16550/uart16550_interface.h"
#include "ibmpc-hardware/chips/optical/optical_interface.h"

#define APP_RUNOS_BOARD_USB_SERIAL_PORTS (IBMPC_HARDWARE_CHIPS_OPTICAL_OHCI_PORTS - IBMPC_HARDWARE_CHIPS_OPTICAL_USB_PORTS)

typedef struct app_runos_board_port_config {
    lib_bool com1, lpt1;
    lib_u8 usb[APP_RUNOS_BOARD_USB_SERIAL_PORTS];
    lib_u8 count;
} app_runos_board_port_config;
typedef struct app_runos_board_ports {
    app_runos_board_port_config config;
    ibmpc_hardware_chips_uart16550_device *uart;
    ibmpc_hardware_board_base_pic_irq_source *irq;
    lib_u64 remaining;
    lib_bool active;
    lib_u8 data;
    lib_u8 control;
} app_runos_board_ports;

lib_status app_runos_board_ports_bind(app_runos_board_ports *ports, const ibmpc_hardware_board_base_profile_services *services);
void app_runos_board_ports_reset(app_runos_board_ports *ports);
void app_runos_board_ports_advance(app_runos_board_ports *ports, lib_u64 ticks);
void app_runos_board_ports_destroy(app_runos_board_ports *ports, x86_core_base_machine_context *core);

#endif
