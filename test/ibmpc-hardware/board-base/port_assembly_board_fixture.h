#ifndef IBMPC_HARDWARE_TEST_BOARD_BASE_PORT_ASSEMBLY_BOARD_FIXTURE_H
#define IBMPC_HARDWARE_TEST_BOARD_BASE_PORT_ASSEMBLY_BOARD_FIXTURE_H
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "ibmpc-hardware/board-base/hdc_config_interface.h"
#include "ibmpc-hardware/board-base/dma_bus_interface.h"
#include "ibmpc-hardware/board-base/media_interface.h"

/* Transient copied assertion values; no private layout or persistent mirror. */
typedef struct ibmpc_hardware_test_board_base_port_assembly_board_observation {
    lib_bool fdc_configured, fdc_zero, fdc_topology_zero;
    lib_bool rtc_configured, rtc_present, rtc_config_zero;
    lib_bool hdc_configured, hdc_zero, hdc_topology_zero, hdc_dma_unbound;
    lib_bool parity_bound, profile_bound;
} ibmpc_hardware_test_board_base_port_assembly_board_observation;

ibmpc_hardware_test_board_base_port_assembly_board_observation ibmpc_hardware_test_board_base_port_assembly_board_capture(
    const ibmpc_hardware_board_base_state *board);
void ibmpc_hardware_test_board_base_port_assembly_reject_ports(lib_bool reject);
lib_bool ibmpc_hardware_test_board_base_port_assembly_ports_rejected(lib_size count);
lib_size ibmpc_hardware_test_board_base_port_assembly_submitted_port_count(void);
lib_status ibmpc_hardware_test_board_base_port_assembly_fdc_setup(ibmpc_hardware_board_base_state *board,
    ibmpc_hardware_board_base_dma_bus **out_dma, ibmpc_hardware_board_base_dma_request_binding *out_request);
lib_status ibmpc_hardware_test_board_base_port_assembly_fdc_try(ibmpc_hardware_board_base_state *board,
    const ibmpc_hardware_board_base_media_registry *media,
    const ibmpc_hardware_board_base_dma_request_binding *request, lib_bool fail_chip);
lib_status ibmpc_hardware_test_board_base_port_assembly_hdc_setup(ibmpc_hardware_board_base_state *board,
    ibmpc_hardware_board_base_hdc_protocol protocol,
    ibmpc_hardware_board_base_dma_bus **out_dma);
lib_status ibmpc_hardware_test_board_base_port_assembly_hdc_try(ibmpc_hardware_board_base_state *board,
    const ibmpc_hardware_board_base_media_registry *media, ibmpc_hardware_board_base_hdc_protocol protocol,
    lib_bool fail_chip);
lib_i32 ibmpc_hardware_test_board_base_port_assembly_refresh_count(ibmpc_hardware_board_base_state *board);
#endif
