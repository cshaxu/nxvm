#ifndef TEST_BOARD_CONTROLLER_FIXTURE_H
#define TEST_BOARD_CONTROLLER_FIXTURE_H
#include "nxvm-hardware/board-base/machine_board_interface.h"
#include "nxvm-hardware/board-base/hdc_config_interface.h"
#include "nxvm-hardware/board-base/fdc_config_interface.h"
#include "nxvm-hardware/chips/fdc8272/fdc8272_interface.h"
#include "nxvm-hardware/chips/hdc/hdc_interface.h"
#include "../fdc_values.h"

lib_bool test_board_fdc_binding_matches(const nxvm_hardware_board_base_state *board,
    const x86_core_machine *machine, nxvm_hardware_board_base_media_id media_id, lib_u8 dma_channel);
nxvm_hardware_board_base_fdc_config test_board_fdc_connection_config(
    const nxvm_hardware_board_base_state *board);
nxvm_hardware_board_base_fdc_drive_bindings test_board_fdc_drive_bindings(
    const nxvm_hardware_board_base_state *board);
lib_bool test_board_fdc_advance_ticks(nxvm_hardware_board_base_state *board, lib_u64 ticks);
void test_board_fdc_reset(nxvm_hardware_board_base_state *board);
void test_board_dma_transfers(nxvm_hardware_board_base_state *board, x86_core_machine *machine,
    lib_u64 transfers, lib_u8 controllers);
void test_board_fdc_advance(nxvm_hardware_board_base_state *board);
void test_board_fdc_refresh(nxvm_hardware_board_base_state *board);
lib_bool test_board_fdc_interrupt_matches(const nxvm_hardware_board_base_state *board,
    lib_bool asserted);
lib_status test_board_fdc_capture(const nxvm_hardware_board_base_state *board,
    x86_fdc_observation *observation);
lib_u8 test_board_controller_scan_interrupt(nxvm_hardware_board_base_state *board);
lib_bool test_board_hdc_binding_is_present(const nxvm_hardware_board_base_state *board);
void test_board_hdc_service(nxvm_hardware_board_base_state *board);
x86_hdc_observation test_board_hdc_observe(const nxvm_hardware_board_base_state *board);
lib_u8 test_board_hdc_irq_pending(const nxvm_hardware_board_base_state *board);
nxvm_hardware_board_base_media_id test_board_hdc_slave_media_id(const nxvm_hardware_board_base_state *board);
nxvm_hardware_board_base_hdc_config test_board_hdc_connection_config(const nxvm_hardware_board_base_state *board);
lib_bool test_board_fdc_advance_due(nxvm_hardware_board_base_state *board);
lib_bool test_board_fdc_finish_command_wait(nxvm_hardware_board_base_state *board);
lib_bool test_board_fdc_irq_source_is_asserted(const nxvm_hardware_board_base_state *board);
#endif
