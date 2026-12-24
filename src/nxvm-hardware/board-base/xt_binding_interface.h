#ifndef NXVM_XT_BINDING_INTERFACE_H
#define NXVM_XT_BINDING_INTERFACE_H
#include "nxvm-hardware/board-base/machine_board_interface.h"
#include "nxvm-hardware/board-xt/xt_ppi_keyboard_interface.h"

extern const nxvm_board_keyboard_binding nxvm_board_xt_binding;
lib_status nxvm_board_set_xt_ppi_fault_input(nxvm_board_state *board,
    nxvm_board_xt_ppi_fault_input input, lib_i32 asserted);
#endif
