#ifndef NXVM_HARDWARE_TEST_BOARD_BASE_PORT_ASSEMBLY_BOARD_FIXTURE_H
#define NXVM_HARDWARE_TEST_BOARD_BASE_PORT_ASSEMBLY_BOARD_FIXTURE_H
#include "nxvm-hardware/board-base/machine_board_interface.h"
#include "nxvm-hardware/board-base/hdc_config_interface.h"
#include "nxvm-hardware/board-base/dma_bus_interface.h"
#include "nxvm-hardware/board-base/media_interface.h"

/* Transient copied assertion values; no private layout or persistent mirror. */
typedef struct nxvm_hardware_test_board_base_port_assembly_board_observation {
    lib_bool fdc_configured, fdc_zero, fdc_topology_zero;
    lib_bool rtc_configured, rtc_present, rtc_config_zero;
    lib_bool hdc_configured, hdc_zero, hdc_topology_zero, hdc_dma_unbound;
    lib_bool parity_bound, profile_bound;
} nxvm_hardware_test_board_base_port_assembly_board_observation;

nxvm_hardware_test_board_base_port_assembly_board_observation nxvm_hardware_test_board_base_port_assembly_board_capture(
    const nxvm_hardware_board_base_state *board);
void nxvm_hardware_test_board_base_port_assembly_reject_ports(lib_bool reject);
lib_bool nxvm_hardware_test_board_base_port_assembly_ports_rejected(lib_size count);
lib_size nxvm_hardware_test_board_base_port_assembly_submitted_port_count(void);
lib_status nxvm_hardware_test_board_base_port_assembly_fdc_setup(nxvm_hardware_board_base_state *board,
    nxvm_hardware_board_base_dma_bus **out_dma, nxvm_hardware_board_base_dma_request_binding *out_request);
lib_status nxvm_hardware_test_board_base_port_assembly_fdc_try(nxvm_hardware_board_base_state *board,
    const nxvm_hardware_board_base_media_registry *media,
    const nxvm_hardware_board_base_dma_request_binding *request, lib_bool fail_chip);
lib_status nxvm_hardware_test_board_base_port_assembly_hdc_setup(nxvm_hardware_board_base_state *board,
    nxvm_hardware_board_base_hdc_protocol protocol,
    nxvm_hardware_board_base_dma_bus **out_dma);
lib_status nxvm_hardware_test_board_base_port_assembly_hdc_try(nxvm_hardware_board_base_state *board,
    const nxvm_hardware_board_base_media_registry *media, nxvm_hardware_board_base_hdc_protocol protocol,
    lib_bool fail_chip);
lib_i32 nxvm_hardware_test_board_base_port_assembly_refresh_count(nxvm_hardware_board_base_state *board);
#endif
