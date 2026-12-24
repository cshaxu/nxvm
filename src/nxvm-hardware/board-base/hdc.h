#ifndef NXVM_HARDWARE_BOARD_BASE_HDC_H
#define NXVM_HARDWARE_BOARD_BASE_HDC_H
#include "nxvm-hardware/board-base/hdc_interface.h"
#include "nxvm-hardware/chips/hdc/hdc_interface.h"
#include "nxvm-hardware/board-base/hdc_config_interface.h"
#include "nxvm-hardware/board-base/dma_bus_interface.h"
#include "nxvm-hardware/board-base/media_interface.h"
#include "nxvm-hardware/board-base/pic_bus_interface.h"
#include "x86-core-base/machine/port_interface.h"

typedef struct nxvm_hardware_board_base_hdc_connection {
    const nxvm_hardware_board_base_media_registry *media_registry;
    nxvm_hardware_board_base_media_id media_id;
    nxvm_hardware_board_base_media_id slave_media_id;
    nxvm_hardware_board_base_pic_irq_source *irq_source;
    nxvm_hardware_board_base_dma_request_binding dma_request;
    void (*dma_request_assert)(void *owner,
        const nxvm_hardware_board_base_dma_request_binding *binding);
    void (*dma_request_deassert)(void *owner,
        const nxvm_hardware_board_base_dma_request_binding *binding);
    void *dma_request_owner;
    nxvm_hardware_board_base_hdc_config config;
} nxvm_hardware_board_base_hdc_connection;


struct nxvm_hardware_board_base_hdc {
    nxvm_hardware_chips_hdc_device *chip;
    nxvm_hardware_board_base_hdc_connection connect;
};

#endif
