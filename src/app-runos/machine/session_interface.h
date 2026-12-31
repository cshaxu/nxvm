#ifndef APP_RUNOS_MACHINE_SESSION_INTERFACE_H
#define APP_RUNOS_MACHINE_SESSION_INTERFACE_H

#include "../board/boot_order_interface.h"
#include "../board/pc_interface.h"

#include "driver_interface.h"

typedef lib_status (*app_runos_machine_presenter)(void *context,
    app_runos_machine_engine *engine, emulator_machine_driver driver);

lib_status app_runos_machine_create(x86_core_base_machine_context **core, ibmpc_hardware_board_base_state **board,
    ibmpc_hardware_board_base_media_registry *media, lib_u32 sectors, lib_u32 memory_mib,
    const app_runos_board_calendar *local,
    app_runos_board_power *power, ibmpc_hardware_board_base_pic_irq_source **optical_irq);

/* The caller destroys *core unless a failed worker join clears the handle. */
lib_status app_runos_machine_session(x86_core_base_machine_context **core, ibmpc_hardware_board_base_state *board,
    lib_bool has_disk, app_runos_board_atapi *cd, app_runos_board_scsi *scsi,
    lib_bool kit, app_runos_board_power *power, const app_runos_board_boot_order *order,
    const app_runos_network_options *network, lib_u32 *pixels, lib_u32 vram_bytes,
    app_runos_machine_presenter present, void *context);

#endif
