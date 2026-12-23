#include "x86-nxvm/board-base/machine_board_state.h"
#include "x86-nxvm/board-base/hdc.h"

lib_status x86_nxvm_board_hdc_service_ata_dma(x86_nxvm_board_hdc *hdc, lib_u8 *staging, lib_size capacity,
    lib_status (*transfer)(void *context, lib_bool to_memory, lib_u8 *data, lib_u32 bytes),
    void *context, lib_bool *serviced)
{
    if (!hdc || hdc->connect.config.protocol != X86_NXVM_BOARD_HDC_PROTOCOL_ATA_PIO ||
        !hdc->connect.config.bus.task_file.ata_dma) return LIB_STATUS_INVALID_STATE;
    return x86_hdc_service_ata_dma(hdc->chip, staging, capacity, transfer, context, serviced);
}

lib_status x86_nxvm_board_service_ata_dma(x86_nxvm_board_state *board, lib_u8 *staging, lib_size capacity,
    lib_status (*transfer)(void *context, lib_bool to_memory, lib_u8 *data, lib_u32 bytes),
    void *context, lib_bool *serviced)
{
    if (!board || !board->hdc_configured) return LIB_STATUS_INVALID_STATE;
    return x86_nxvm_board_hdc_service_ata_dma(board->hdc, staging, capacity,
        transfer, context, serviced);
}
