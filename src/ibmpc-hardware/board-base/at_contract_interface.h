#ifndef IBMPC_HARDWARE_BOARD_BASE_AT_CONTRACT_INTERFACE_H
#define IBMPC_HARDWARE_BOARD_BASE_AT_CONTRACT_INTERFACE_H

#include "ibmpc-hardware/board-at/wiring_interface.h"
#include "ibmpc-hardware/board-base/profile_contract_interface.h"

/* Project explicit AT endpoints and complete Core input into one copied
 * electrical contract. No model defaults or firmware/media policy are chosen.
 * Failure clears output; inputs must not alias it. App validates its final
 * policy/options with ibmpc_hardware_board_base_contract_validate before publication. */
lib_status ibmpc_hardware_board_base_at_contract_materialize(const ibmpc_hardware_board_base_contract_core_input *core,
    const ibmpc_hardware_board_at_port_leaf *leaves, lib_size leaf_count,
    const ibmpc_hardware_board_at_route *routes, lib_size route_count, lib_u32 enabled_devices,
    lib_bool cga_memory, ibmpc_hardware_board_base_contract_values *out_values);

#endif
