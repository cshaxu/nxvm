#ifndef IBMPC_HARDWARE_TEST_BOARD_BASE_DMA_COMPETITION_FIXTURE_H
#define IBMPC_HARDWARE_TEST_BOARD_BASE_DMA_COMPETITION_FIXTURE_H
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "ibmpc-hardware/board-base/dma_bus_interface.h"

/* Board owns DMA and finalizes it with Core's attachment. The integration
 * fixture publishes only existing opaque handles, never either private layout. */
lib_status ibmpc_hardware_test_board_base_dma_competition_create(const ibmpc_hardware_board_base_config *config,
    const ibmpc_hardware_board_base_dma_channel_provider *provider, void *source,
    x86_core_base_machine_context **out_machine, ibmpc_hardware_board_base_dma_bus **out_dma,
    ibmpc_hardware_board_base_dma_request_binding *out_binding);
lib_status ibmpc_hardware_test_board_base_dma_competition_program_channel2(x86_core_base_machine_context *machine);
#endif
