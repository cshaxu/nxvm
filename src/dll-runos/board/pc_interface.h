#ifndef DLL_RUNOS_BOARD_PC_INTERFACE_H
#define DLL_RUNOS_BOARD_PC_INTERFACE_H

#include "power_interface.h"

#include "ibmpc-hardware/board-base/machine_board_interface.h"

/* Local civil time at power-on. Sunday is 1. */
typedef struct dll_runos_board_calendar {
    lib_u16 year, month, day, weekday;
    lib_u16 hour, minute, second;
} dll_runos_board_calendar;

/* Returns an unfrozen Machine which owns its Board and all AT devices. */
lib_status dll_runos_board_pc_create(x86_core_base_machine_context **out, ibmpc_hardware_board_base_state **board,
    ibmpc_hardware_board_base_media_registry *media, lib_u32 sectors, lib_u32 memory_bytes,
    const dll_runos_board_calendar *local, const lib_u8 *font,
    dll_runos_board_power *power, ibmpc_hardware_board_base_pic_irq_source **optical_irq);

lib_status dll_runos_board_pc_install_reset_control(x86_core_base_machine_context *core);

#endif
