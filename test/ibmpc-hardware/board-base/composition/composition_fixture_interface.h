#ifndef IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_COMPOSITION_FIXTURE_INTERFACE_H
#define IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_COMPOSITION_FIXTURE_INTERFACE_H
#include "x86-core-base/machine/machine_interface.h"
#include "x86-core-base/machine/firmware_interface.h"

/* Public opaque registration lifetime for CPU/PIC wiring assays. */
x86_core_base_machine_context *ibmpc_hardware_test_board_base_composition_port_owner_create(void);
void ibmpc_hardware_test_board_base_composition_port_owner_destroy(x86_core_base_machine_context *machine);

/* Operational stopped-bus probes: reads consume data and writes submit zero.
 * Callers must reset before relying on the devices' initial state again. */
lib_bool ibmpc_hardware_test_board_base_composition_port_accepts_read(x86_core_base_machine_context *machine, lib_u16 port);
lib_bool ibmpc_hardware_test_board_base_composition_port_accepts_write(x86_core_base_machine_context *machine, lib_u16 port);
void ibmpc_hardware_test_board_base_composition_write_port_after_run(x86_core_base_machine_context *machine, lib_u16 port, lib_u32 value);
lib_bool ibmpc_hardware_test_board_base_composition_a20_is_enabled(const x86_core_base_machine_context *machine);
lib_u64 ibmpc_hardware_test_board_base_composition_elapsed_ticks(const x86_core_base_machine_context *machine);
lib_bool ibmpc_hardware_test_board_base_composition_cpu_is_halted(const x86_core_base_machine_context *machine);
lib_u32 ibmpc_hardware_test_board_base_composition_read_port_after_run(x86_core_base_machine_context *machine, lib_u16 port);
#endif
