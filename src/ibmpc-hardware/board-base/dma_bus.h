/* Copyright 2012-2026 Neko. */
#ifndef IBMPC_HARDWARE_BOARD_BASE_DMA_BUS_H
#define IBMPC_HARDWARE_BOARD_BASE_DMA_BUS_H
#include "ibmpc-hardware/board-base/dma_bus_interface.h"
#define IBMPC_HARDWARE_BOARD_BASE_VDMA_CHANNEL_COUNT 4u
typedef struct ibmpc_hardware_board_base_dma {
    ibmpc_hardware_chips_dma8237_device *device;
    struct {
        lib_bool cascade_idle;
        lib_u8 page[IBMPC_HARDWARE_BOARD_BASE_VDMA_CHANNEL_COUNT];
        lib_u8 page_spare[8];
        lib_u8 page_scratch[16];
    } data;
    struct {
        ibmpc_hardware_board_base_latch *latch;
        struct ibmpc_hardware_board_base_dma *peer;
        ibmpc_hardware_board_base_dma_device_provider read_provider[IBMPC_HARDWARE_BOARD_BASE_VDMA_CHANNEL_COUNT];
        ibmpc_hardware_board_base_dma_device_provider write_provider[IBMPC_HARDWARE_BOARD_BASE_VDMA_CHANNEL_COUNT];
        ibmpc_hardware_board_base_dma_device_provider close_provider[IBMPC_HARDWARE_BOARD_BASE_VDMA_CHANNEL_COUNT];
        void *device_owner[IBMPC_HARDWARE_BOARD_BASE_VDMA_CHANNEL_COUNT];
        lib_uptr request_token;
        lib_bool page_ports_plain_scratch;
    } connect;
} ibmpc_hardware_board_base_dma;
struct ibmpc_hardware_board_base_dma_bus {
    ibmpc_hardware_board_base_latch latch;
    ibmpc_hardware_board_base_dma primary;
    ibmpc_hardware_board_base_dma secondary;
};
#endif
