#ifndef RUNOS_MACHINE_SESSION_H
#define RUNOS_MACHINE_SESSION_H

#include "../board/pc.h"

/* The caller destroys *core unless a failed worker join clears the handle. */
lib_status runos_session(x86_core_machine **core, x86_nxvm_board_state *board);

#endif
