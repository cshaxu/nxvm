#ifndef RUNOS_MACHINE_SESSION_H
#define RUNOS_MACHINE_SESSION_H

#include "../board/boot_order_interface.h"
#include "../board/pc_interface.h"

#include "driver_interface.h"

typedef lib_status (*runos_presenter)(runos_engine *engine, emulator_machine_driver driver);

/* The caller destroys *core unless a failed worker join clears the handle. */
lib_status runos_session(x86_core_base_machine_context **core, nxvm_hardware_board_base_state *board,
    lib_bool has_disk, runos_atapi *cd, runos_scsi *scsi,
    lib_bool kit, runos_power *power, const runos_boot_order *order, runos_presenter present);

#endif
