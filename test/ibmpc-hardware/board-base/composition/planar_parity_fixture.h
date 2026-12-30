#ifndef IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_PLANAR_PARITY_FIXTURE_H
#define IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_PLANAR_PARITY_FIXTURE_H
#include "ibmpc-hardware/board-base/machine_board_interface.h"

/* Board wiring uses public fault and exclusive-lease operations. Storage
 * corruption and allocator identities stay with the Machine owner tests. */
lib_i32 ibmpc_hardware_test_board_base_composition_planar_parity_memory_fault(x86_core_base_machine_context *machine,
    ibmpc_hardware_board_base_state *board);
lib_i32 ibmpc_hardware_test_board_base_composition_planar_parity_memory_binding(x86_core_base_machine_context *machine,
    const void *expected);
lib_i32 ibmpc_hardware_test_board_base_composition_planar_parity_unbound_reconfigure(void);
#endif
