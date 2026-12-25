#ifndef APP_RUNOS_MACHINE_SESSION_INTERFACE_H
#define APP_RUNOS_MACHINE_SESSION_INTERFACE_H

#include "../board/boot_order_interface.h"
#include "../board/pc_interface.h"

#include "driver_interface.h"

typedef lib_status (*app_runos_machine_presenter)(app_runos_machine_engine *engine, emulator_machine_driver driver);

/* The caller destroys *core unless a failed worker join clears the handle. */
lib_status app_runos_machine_session(x86_core_base_machine_context **core, nxvm_hardware_board_base_state *board,
    lib_bool has_disk, app_runos_board_atapi *cd, app_runos_board_scsi *scsi,
    lib_bool kit, app_runos_board_power *power, const app_runos_board_boot_order *order, app_runos_machine_presenter present);

#endif
