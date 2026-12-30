#ifndef IBMPC_HARDWARE_BOARD_BASE_HDC_H
#define IBMPC_HARDWARE_BOARD_BASE_HDC_H
#include "ibmpc-hardware/board-base/hdc_interface.h"
#include "ibmpc-hardware/chips/hdc/hdc_interface.h"
#include "ibmpc-hardware/board-base/hdc_config_interface.h"
#include "ibmpc-hardware/board-base/dma_bus_interface.h"
#include "ibmpc-hardware/board-base/media_interface.h"
#include "ibmpc-hardware/board-base/pic_bus_interface.h"
#include "x86-core-base/machine/port_interface.h"

typedef struct ibmpc_hardware_board_base_hdc_connection {
    const ibmpc_hardware_board_base_media_registry *media_registry;
    ibmpc_hardware_board_base_media_id media_id;
    ibmpc_hardware_board_base_media_id slave_media_id;
    ibmpc_hardware_board_base_pic_irq_source *irq_source;
    ibmpc_hardware_board_base_dma_request_binding dma_request;
    void (*dma_request_assert)(void *owner,
        const ibmpc_hardware_board_base_dma_request_binding *binding);
    void (*dma_request_deassert)(void *owner,
        const ibmpc_hardware_board_base_dma_request_binding *binding);
    void *dma_request_owner;
    ibmpc_hardware_board_base_hdc_config config;
} ibmpc_hardware_board_base_hdc_connection;


struct ibmpc_hardware_board_base_hdc {
    ibmpc_hardware_chips_hdc_device *chip;
    ibmpc_hardware_board_base_hdc_connection connect;
};

#endif
