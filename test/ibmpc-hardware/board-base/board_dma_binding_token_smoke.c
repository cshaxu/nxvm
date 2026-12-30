#include "lib/types/file_interface.h"
#include "lib/types/scalar_interface.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "ibmpc-hardware/board-base/machine_board_state.h"
#include "ibmpc-hardware/board-base/media_interface.h"

static const ibmpc_hardware_board_base_config ibmpc_hardware_test_board_base_dma_binding_token_config = {
    .memory_bytes = (2u * 1024u * 1024u),
    .cpu_profile = X86_CORE_BASE_CPU_PROFILE_8086,
    .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE,
    .ticks_per_instruction = 1u
};

static const ibmpc_hardware_board_base_dma_wiring ibmpc_hardware_test_board_base_dma_binding_token_wiring = {
    .fdc_channel = 2u,
    .controller_count = IBMPC_HARDWARE_BOARD_BASE_DMA_CONTROLLER_COUNT,
    .cascade_channel = IBMPC_HARDWARE_BOARD_BASE_DMA_CASCADE_CHANNEL
};

static const ibmpc_hardware_board_base_fdc_config ibmpc_hardware_test_board_base_dma_binding_token_fdc_config = {
    .dor_port = 0x03f2u, .status_port = 0x03f4u, .data_port = 0x03f5u,
    .direction_port = 0x03f7u, .control_port = 0x03f7u,
    .irq = 6u, .dma_channel = 2u
};

static ibmpc_hardware_board_base_fdc_topology ibmpc_hardware_test_board_base_dma_binding_token_topology(
    ibmpc_hardware_board_base_media_registry *media,
    ibmpc_hardware_board_base_dma_request_binding request)
{
    ibmpc_hardware_board_base_fdc_topology topology = {0};

    topology.media_registry = media;
    topology.drives.media_id[0] = IBMPC_HARDWARE_BOARD_BASE_MEDIA_ID_INVALID;
    topology.drives.media_id[1] = IBMPC_HARDWARE_BOARD_BASE_MEDIA_ID_INVALID;
    topology.drives.media_id[2] = IBMPC_HARDWARE_BOARD_BASE_MEDIA_ID_INVALID;
    topology.drives.media_id[3] = IBMPC_HARDWARE_BOARD_BASE_MEDIA_ID_INVALID;
    topology.dma_request = request;
    topology.config = ibmpc_hardware_test_board_base_dma_binding_token_fdc_config;
    return topology;
}

lib_i32 main(void)
{
    ibmpc_hardware_board_base_media_registry *media = LIB_NULL;
    ibmpc_hardware_board_base_dma_request_binding first_request = {0};
    ibmpc_hardware_board_base_dma_request_binding second_request = {0};
    ibmpc_hardware_board_base_fdc_topology first_topology;
    ibmpc_hardware_board_base_fdc_topology second_topology;
    x86_core_base_machine_context *first = LIB_NULL;
    ibmpc_hardware_board_base_state *first_board = LIB_NULL;
    x86_core_base_machine_context *second = LIB_NULL;
    ibmpc_hardware_board_base_state *second_board = LIB_NULL;
    lib_i32 failed = 0;

    if (ibmpc_hardware_board_base_media_registry_create(&media) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_create(&ibmpc_hardware_test_board_base_dma_binding_token_config, &first, &first_board) !=
            LIB_STATUS_OK ||
        ibmpc_hardware_board_base_create(&ibmpc_hardware_test_board_base_dma_binding_token_config, &second, &second_board) !=
            LIB_STATUS_OK ||
        ibmpc_hardware_board_base_configure_dma(first_board, &ibmpc_hardware_test_board_base_dma_binding_token_wiring,
            &first_request) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_configure_dma(second_board, &ibmpc_hardware_test_board_base_dma_binding_token_wiring,
            &second_request) != LIB_STATUS_OK ||
        first_request.core_token == 0u || second_request.core_token == 0u ||
        first_request.core_token == second_request.core_token) {
        failed = 1;
        goto done;
    }

    first_topology = ibmpc_hardware_test_board_base_dma_binding_token_topology(media, first_request);
    second_topology = ibmpc_hardware_test_board_base_dma_binding_token_topology(media, second_request);
    if (ibmpc_hardware_board_base_configure_fdc(first_board, &second_topology) !=
            LIB_STATUS_INVALID_ARGUMENT ||
        ibmpc_hardware_board_base_configure_fdc(second_board, &first_topology) !=
            LIB_STATUS_INVALID_ARGUMENT ||
        ibmpc_hardware_board_base_configure_fdc(first_board, &first_topology) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_configure_fdc(second_board, &second_topology) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(first) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(second) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(first) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(second) != LIB_STATUS_OK) {
        failed = 1;
    }

done:
    x86_core_base_machine_destroy(second);
    x86_core_base_machine_destroy(first);
    ibmpc_hardware_board_base_media_registry_destroy(media);
    if (failed) return 1;
    lib_c_printf("%s\n", "DMA-BINDING-TOKEN:OK");
    return 0;
}
