#ifndef DLL_RUNOS_PRODUCT_HOST_PORTS_H
#define DLL_RUNOS_PRODUCT_HOST_PORTS_H

#include "lib/types/scalar_interface.h"
#include "../board/ports_interface.h"

/* Startup snapshot of active Ports devices. No peripheral handles are opened. */
lib_status dll_runos_product_host_ports(dll_runos_board_port_config *config);

void dll_runos_product_port_collect(dll_runos_board_port_config *config,
    const wchar_t *id, const wchar_t *name, const wchar_t *service);

#endif
