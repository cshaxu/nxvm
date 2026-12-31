#ifndef APP_RUNOS_BOARD_INPUT_INTERFACE_H
#define APP_RUNOS_BOARD_INPUT_INTERFACE_H

#include "kvm/types/event_interface.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"

/* Deliver physical keys and relative motion on the executor at a safe boundary. */
lib_status app_runos_board_input(ibmpc_hardware_board_base_state *board, const kvm_types_input_event *event);

#endif
