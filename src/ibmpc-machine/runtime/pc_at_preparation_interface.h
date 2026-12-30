#ifndef IBMPC_MACHINE_RUNTIME_PC_AT_PREPARATION_INTERFACE_H
#define IBMPC_MACHINE_RUNTIME_PC_AT_PREPARATION_INTERFACE_H

#include "ibmpc-machine/runtime/input_interface.h"
#include "ibmpc-hardware/board-base/pc_at_profile_interface.h"

/* App supplies the board snapshot, drive kind and media kind. It retains neither
 * pointer. Machine derives the construction fields and owns the ROM copies. */
typedef lib_status (*ibmpc_machine_runtime_pc_at_profile_prepare)(const ibmpc_machine_runtime_config *config,
    ibmpc_hardware_board_base_pc_at_plan_snapshot *profile,
    ibmpc_machine_runtime_construction *construction);
lib_status ibmpc_machine_runtime_pc_at_construction_create(const ibmpc_machine_runtime_config *config,
    const ibmpc_machine_runtime_assets *assets, ibmpc_machine_runtime_pc_at_profile_prepare prepare,
    ibmpc_machine_runtime_construction *out_construction);

#endif
