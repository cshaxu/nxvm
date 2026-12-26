#ifndef APP_RUNOS_PRODUCT_HOST_PORTS_H
#define APP_RUNOS_PRODUCT_HOST_PORTS_H

#include "lib/types/scalar_interface.h"
#include "../board/ports_interface.h"

/* Startup snapshot of active Ports devices. No peripheral handles are opened. */
lib_status app_runos_product_host_ports(app_runos_board_port_config *config);

void app_runos_product_port_collect(app_runos_board_port_config *config, lib_bool *usb,
    const wchar_t *id, const wchar_t *name, const wchar_t *service);
void app_runos_product_port_resolve(app_runos_board_port_config *config, const lib_bool *usb);

#endif
