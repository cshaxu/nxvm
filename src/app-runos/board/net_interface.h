#ifndef APP_RUNOS_BOARD_NET_INTERFACE_H
#define APP_RUNOS_BOARD_NET_INTERFACE_H

#include "pci_interface.h"

typedef struct app_runos_board_net {
    app_runos_board_pci_function pci;
    app_runos_board_pci_bus *bus;
    lib_u8 regs[256];
    lib_u8 pending;
} app_runos_board_net;

lib_status app_runos_board_net_install(app_runos_board_net *net, app_runos_board_pci_bus *bus);
void app_runos_board_net_service(app_runos_board_net *net);
void app_runos_board_net_reset(app_runos_board_net *net);

#endif
