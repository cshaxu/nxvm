#ifndef RUNOS_BOARD_PC_H
#define RUNOS_BOARD_PC_H

#include "x86-core-base/machine/machine_interface.h"

/* Returns an unfrozen Machine which owns its Board and all AT devices. */
lib_status runos_pc_create(x86_core_machine **out);

#endif
