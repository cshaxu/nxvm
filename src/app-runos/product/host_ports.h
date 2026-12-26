#ifndef APP_RUNOS_PRODUCT_HOST_PORTS_H
#define APP_RUNOS_PRODUCT_HOST_PORTS_H

#include "../board/ports_interface.h"

/* Startup snapshot of active Ports devices. No peripheral handles are opened. */
lib_status app_runos_product_host_ports(app_runos_board_port_config *config);

#endif
