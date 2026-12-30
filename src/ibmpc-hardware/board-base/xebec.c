#include "ibmpc-hardware/board-base/hdc.h"

static void ibmpc_hardware_board_base_hdc_dma_read(void *context, ibmpc_hardware_board_base_latch *latch)
{
    ibmpc_hardware_board_base_hdc *hdc = context;
    if (hdc != LIB_NULL && latch != LIB_NULL)
        ibmpc_hardware_chips_hdc_dma_read(hdc->chip, &latch->data.byte);
}

static void ibmpc_hardware_board_base_hdc_dma_write(void *context, ibmpc_hardware_board_base_latch *latch)
{
    ibmpc_hardware_board_base_hdc *hdc = context;
    if (hdc != LIB_NULL && latch != LIB_NULL)
        ibmpc_hardware_chips_hdc_dma_write(hdc->chip, latch->data.byte);
}

static void ibmpc_hardware_board_base_hdc_dma_terminal(void *context, ibmpc_hardware_board_base_latch *latch)
{
    ibmpc_hardware_board_base_hdc *hdc = context;
    (void)latch;
    if (hdc != LIB_NULL) ibmpc_hardware_chips_hdc_terminal_count(hdc->chip);
}

static const ibmpc_hardware_board_base_dma_channel_provider ibmpc_hardware_board_base_xebec_dma = {
    ibmpc_hardware_board_base_hdc_dma_read, ibmpc_hardware_board_base_hdc_dma_write, ibmpc_hardware_board_base_hdc_dma_terminal
};

const ibmpc_hardware_board_base_hdc_model ibmpc_hardware_board_base_xebec = {&ibmpc_hardware_chips_hdc_xebec, &ibmpc_hardware_board_base_xebec_dma};
