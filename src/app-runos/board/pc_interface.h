#ifndef RUNOS_BOARD_PC_H
#define RUNOS_BOARD_PC_H

#include "power_interface.h"

#include "nxvm-hardware/board-base/machine_board_interface.h"

/* Local civil time at power-on. Sunday is 1. */
typedef struct runos_calendar {
    lib_u16 year, month, day, weekday;
    lib_u16 hour, minute, second;
} runos_calendar;

/* Returns an unfrozen Machine which owns its Board and all AT devices. */
lib_status runos_pc_create(x86_core_base_machine_context **out, nxvm_hardware_board_base_state **board,
    nxvm_hardware_board_base_media_registry *media, lib_u32 sectors, const runos_calendar *local,
    runos_power *power, nxvm_hardware_board_base_pic_irq_source **optical_irq);

lib_status runos_pc_install_reset_control(x86_core_base_machine_context *core);

#endif
