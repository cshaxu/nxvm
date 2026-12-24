#ifndef RUNOS_BOARD_INPUT_H
#define RUNOS_BOARD_INPUT_H

#include "kvm/types/event_interface.h"
#include "nxvm-hardware/board-base/machine_board_interface.h"

/* Deliver physical keys and relative motion on the executor at a safe boundary. */
lib_status runos_input(nxvm_hardware_board_base_state *board, const kvm_types_input_event *event);

#endif
