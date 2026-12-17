#ifndef RUNOS_BOARD_PC_H
#define RUNOS_BOARD_PC_H

#include "x86-nxvm/board-base/machine_board_interface.h"

/* Returns an unfrozen Machine which owns its Board and all AT devices. */
lib_status runos_pc_create(x86_core_machine **out, x86_nxvm_board_state **board,
    x86_nxvm_board_media_registry *media, lib_u32 sectors);

#endif
