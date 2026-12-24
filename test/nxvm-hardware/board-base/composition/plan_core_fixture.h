#ifndef NXVM_HARDWARE_TEST_BOARD_BASE_COMPOSITION_PLAN_CORE_FIXTURE_H
#define NXVM_HARDWARE_TEST_BOARD_BASE_COMPOSITION_PLAN_CORE_FIXTURE_H
#include "nxvm-hardware/board-base/machine_board_interface.h"
#include "nxvm-hardware/board-base/dma_bus_interface.h"

/* Board wiring uses only public Machine construction, routes and observation. */
lib_i32 nxvm_hardware_test_board_base_composition_plan_board_device_failures(const nxvm_hardware_board_base_config *configuration);
lib_i32 nxvm_hardware_test_board_base_composition_plan_core_xt_routes(x86_core_base_machine_context *machine, lib_bool after_reset);
lib_i32 nxvm_hardware_test_board_base_composition_plan_core_pit_deadline(x86_core_base_machine_context *machine,
    nxvm_hardware_board_base_state *board);
lib_i32 nxvm_hardware_test_board_base_composition_plan_core_dma_deadline(x86_core_base_machine_context *machine,
    nxvm_hardware_board_base_dma_bus *dma, const nxvm_hardware_board_base_dma_request_binding *binding);
#endif
