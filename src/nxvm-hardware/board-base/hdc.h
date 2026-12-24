#ifndef NXVM_BOARD_HDC_H
#define NXVM_BOARD_HDC_H
#include "nxvm-hardware/board-base/hdc_interface.h"
#include "nxvm-hardware/chips/hdc/hdc_interface.h"
#include "nxvm-hardware/board-base/hdc_config_interface.h"
#include "nxvm-hardware/board-base/dma_bus_interface.h"
#include "nxvm-hardware/board-base/media_interface.h"
#include "nxvm-hardware/board-base/pic_bus_interface.h"
#include "x86-core-base/machine/port_interface.h"

typedef struct nxvm_board_hdc_connection {
    const nxvm_board_media_registry *media_registry;
    nxvm_board_media_id media_id;
    nxvm_board_media_id slave_media_id;
    nxvm_board_pic_irq_source *irq_source;
    nxvm_board_dma_request_binding dma_request;
    void (*dma_request_assert)(void *owner,
        const nxvm_board_dma_request_binding *binding);
    void (*dma_request_deassert)(void *owner,
        const nxvm_board_dma_request_binding *binding);
    void *dma_request_owner;
    nxvm_board_hdc_config config;
} nxvm_board_hdc_connection;


struct nxvm_board_hdc {
    x86_hdc *chip;
    nxvm_board_hdc_connection connect;
};

#endif
