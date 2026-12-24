#ifndef NXVM_MACHINE_RUNTIME_PC_AT_PREPARATION_INTERFACE_H
#define NXVM_MACHINE_RUNTIME_PC_AT_PREPARATION_INTERFACE_H

#include "nxvm-machine/runtime/input_interface.h"
#include "nxvm-hardware/board-base/pc_at_profile_interface.h"

/* App supplies the board snapshot, drive kind and media kind. It retains neither
 * pointer. Machine derives the construction fields and owns the ROM copies. */
typedef lib_status (*nxvm_machine_runtime_pc_at_profile_prepare)(const nxvm_machine_runtime_config *config,
    nxvm_hardware_board_base_pc_at_plan_snapshot *profile,
    nxvm_machine_runtime_construction *construction);
lib_status nxvm_machine_runtime_pc_at_construction_create(const nxvm_machine_runtime_config *config,
    const nxvm_machine_runtime_assets *assets, nxvm_machine_runtime_pc_at_profile_prepare prepare,
    nxvm_machine_runtime_construction *out_construction);

#endif
