#include "ibmpc-hardware/board-base/machine_board_state.h"
#include "ibmpc-hardware/board-base/hdc.h"

lib_status ibmpc_hardware_board_base_hdc_service_ata_dma(ibmpc_hardware_board_base_hdc *hdc, lib_u8 *staging, lib_size capacity,
    lib_status (*transfer)(void *context, lib_bool to_memory, lib_u8 *data, lib_u32 bytes),
    void *context, lib_bool *serviced)
{
    if (!hdc || hdc->connect.config.protocol != IBMPC_HARDWARE_BOARD_BASE_HDC_PROTOCOL_ATA_PIO ||
        !hdc->connect.config.bus.task_file.ata_dma) return LIB_STATUS_INVALID_STATE;
    return ibmpc_hardware_chips_hdc_service_ata_dma(hdc->chip, staging, capacity, transfer, context, serviced);
}

lib_status ibmpc_hardware_board_base_service_ata_dma(ibmpc_hardware_board_base_state *board, lib_u8 *staging, lib_size capacity,
    lib_status (*transfer)(void *context, lib_bool to_memory, lib_u8 *data, lib_u32 bytes),
    void *context, lib_bool *serviced)
{
    if (!board || !board->hdc_configured) return LIB_STATUS_INVALID_STATE;
    return ibmpc_hardware_board_base_hdc_service_ata_dma(board->hdc, staging, capacity,
        transfer, context, serviced);
}
