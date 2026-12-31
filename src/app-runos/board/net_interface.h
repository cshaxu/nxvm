#ifndef APP_RUNOS_BOARD_NET_INTERFACE_H
#define APP_RUNOS_BOARD_NET_INTERFACE_H

#include "pci_interface.h"
#include "../network/link_interface.h"

typedef struct app_runos_board_net {
    app_runos_board_pci_function pci;
    app_runos_board_pci_bus *bus;
    lib_u8 regs[256];
    lib_u8 pending;
    app_runos_network_link link;
    struct {
        lib_u16 rom[64], phy[32], serial;
        lib_u8 bits, mac[6], config[22];
        lib_u32 cu, ru, tx_base, rx_base, stats, counters[17];
        lib_u8 index;
        lib_u8 multicast[64][6];
        lib_u16 multicast_bytes;
    } intel;
} app_runos_board_net;

void app_runos_board_receive_frame(void *owner, const lib_u8 *packet, lib_u32 bytes);
lib_status app_runos_board_net_install(app_runos_board_net *net, app_runos_board_pci_bus *bus, lib_u8 index);
void app_runos_board_net_service(app_runos_board_net *net);
void app_runos_board_net_reset(app_runos_board_net *net);

#endif
