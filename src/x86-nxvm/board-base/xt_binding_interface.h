#ifndef X86_NXVM_XT_BINDING_INTERFACE_H
#define X86_NXVM_XT_BINDING_INTERFACE_H
#include "x86-nxvm/board-base/machine_board_interface.h"
#include "x86-nxvm/board-xt/xt_ppi_keyboard_interface.h"

extern const x86_nxvm_board_keyboard_binding x86_nxvm_board_xt_binding;
lib_status x86_nxvm_board_set_xt_ppi_fault_input(x86_nxvm_board_state *board,
    x86_nxvm_board_xt_ppi_fault_input input, lib_i32 asserted);
#endif
