#ifndef NXVM_HARDWARE_BOARD_BASE_XT_BINDING_INTERFACE_H
#define NXVM_HARDWARE_BOARD_BASE_XT_BINDING_INTERFACE_H
#include "nxvm-hardware/board-base/machine_board_interface.h"
#include "nxvm-hardware/board-xt/xt_ppi_keyboard_interface.h"

extern const nxvm_hardware_board_base_keyboard_binding nxvm_hardware_board_base_xt_binding;
lib_status nxvm_hardware_board_base_set_xt_ppi_fault_input(nxvm_hardware_board_base_state *board,
    nxvm_hardware_board_xt_ppi_fault_input input, lib_i32 asserted);
#endif
