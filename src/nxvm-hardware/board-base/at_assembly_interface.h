#ifndef NXVM_HARDWARE_BOARD_BASE_AT_ASSEMBLY_INTERFACE_H
#define NXVM_HARDWARE_BOARD_BASE_AT_ASSEMBLY_INTERFACE_H

#include "nxvm-hardware/board-at/wiring_interface.h"
#include "nxvm-hardware/board-base/fdc_config_interface.h"
#include "nxvm-hardware/board-base/machine_board_interface.h"

/* Project explicit endpoints into existing copied configs. No machine defaults
 * or memory/video policy are selected. Missing endpoints leave output intact.
 * Topology input supplies display/RTC values; AT display/RTC/DMA are enabled. */
lib_status nxvm_hardware_board_base_at_topology_materialize(const nxvm_hardware_board_at_port_leaf *leaves,
    lib_size leaf_count, const nxvm_hardware_board_at_route *routes, lib_size route_count,
    nxvm_hardware_board_base_plan_topology *topology);
lib_status nxvm_hardware_board_base_at_fdc_materialize(const nxvm_hardware_board_at_port_leaf *leaves,
    lib_size leaf_count, const nxvm_hardware_board_at_route *routes, lib_size route_count,
    nxvm_hardware_board_base_fdc_config *fdc);

#endif
