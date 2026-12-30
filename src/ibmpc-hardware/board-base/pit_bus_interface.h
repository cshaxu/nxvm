#ifndef IBMPC_HARDWARE_BOARD_BASE_PIT_BUS_INTERFACE_H
#define IBMPC_HARDWARE_BOARD_BASE_PIT_BUS_INTERFACE_H
#include "ibmpc-hardware/chips/pit825x/pit825x_interface.h"
#include "x86-core-base/machine/port_interface.h"

/* Construction only. The board owns the opaque timer; Core copies all four
 * routes atomically. The timer must outlive route dispatch. Serialize access
 * and remove its owner routes or destroy the whole Core before reusing them.
 * Serialized Core attachment finalization may destroy the chip immediately
 * before Core discards its routes; no dispatch runs during that teardown. */
lib_status ibmpc_hardware_board_base_pit_install_ports(x86_core_base_machine_context *machine,
    ibmpc_hardware_chips_pit825x_device *device, lib_u16 base_port);
#endif
