#include "nxvm-hardware/board-base/hdc.h"

static void nxvm_hardware_board_base_hdc_dma_read(void *context, nxvm_hardware_board_base_latch *latch)
{
    nxvm_hardware_board_base_hdc *hdc = context;
    if (hdc != LIB_NULL && latch != LIB_NULL)
        nxvm_hardware_chips_hdc_dma_read(hdc->chip, &latch->data.byte);
}

static void nxvm_hardware_board_base_hdc_dma_write(void *context, nxvm_hardware_board_base_latch *latch)
{
    nxvm_hardware_board_base_hdc *hdc = context;
    if (hdc != LIB_NULL && latch != LIB_NULL)
        nxvm_hardware_chips_hdc_dma_write(hdc->chip, latch->data.byte);
}

static void nxvm_hardware_board_base_hdc_dma_terminal(void *context, nxvm_hardware_board_base_latch *latch)
{
    nxvm_hardware_board_base_hdc *hdc = context;
    (void)latch;
    if (hdc != LIB_NULL) nxvm_hardware_chips_hdc_terminal_count(hdc->chip);
}

static const nxvm_hardware_board_base_dma_channel_provider nxvm_hardware_board_base_xebec_dma = {
    nxvm_hardware_board_base_hdc_dma_read, nxvm_hardware_board_base_hdc_dma_write, nxvm_hardware_board_base_hdc_dma_terminal
};

const nxvm_hardware_board_base_hdc_model nxvm_hardware_board_base_xebec = {&nxvm_hardware_chips_hdc_xebec, &nxvm_hardware_board_base_xebec_dma};
