#include "x86-nxvm/board-base/hdc.h"

static void hdc_dma_read(void *context, t_latch *latch)
{
    x86_nxvm_board_hdc *hdc = context;
    if (hdc != LIB_NULL && latch != LIB_NULL)
        x86_hdc_dma_read(hdc->chip, &latch->data.byte);
}

static void hdc_dma_write(void *context, t_latch *latch)
{
    x86_nxvm_board_hdc *hdc = context;
    if (hdc != LIB_NULL && latch != LIB_NULL)
        x86_hdc_dma_write(hdc->chip, latch->data.byte);
}

static void hdc_dma_terminal(void *context, t_latch *latch)
{
    x86_nxvm_board_hdc *hdc = context;
    (void)latch;
    if (hdc != LIB_NULL) x86_hdc_terminal_count(hdc->chip);
}

static const x86_nxvm_board_dma_channel_provider dma = {
    hdc_dma_read, hdc_dma_write, hdc_dma_terminal
};

const x86_nxvm_board_hdc_model x86_nxvm_board_xebec = {&x86_hdc_xebec, &dma};
