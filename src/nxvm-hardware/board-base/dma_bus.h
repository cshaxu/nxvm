/* Copyright 2012-2026 Neko. */
#ifndef NXVM_HARDWARE_BOARD_BASE_DMA_BUS_H
#define NXVM_HARDWARE_BOARD_BASE_DMA_BUS_H
#include "nxvm-hardware/board-base/dma_bus_interface.h"
#define NXVM_HARDWARE_BOARD_BASE_VDMA_CHANNEL_COUNT 4u
typedef struct nxvm_hardware_board_base_dma {
    nxvm_hardware_chips_dma8237_device *device;
    struct {
        lib_bool cascade_idle;
        lib_u8 page[NXVM_HARDWARE_BOARD_BASE_VDMA_CHANNEL_COUNT];
        lib_u8 page_spare[8];
        lib_u8 page_scratch[16];
    } data;
    struct {
        nxvm_hardware_board_base_latch *latch;
        struct nxvm_hardware_board_base_dma *peer;
        nxvm_hardware_board_base_dma_device_provider read_provider[NXVM_HARDWARE_BOARD_BASE_VDMA_CHANNEL_COUNT];
        nxvm_hardware_board_base_dma_device_provider write_provider[NXVM_HARDWARE_BOARD_BASE_VDMA_CHANNEL_COUNT];
        nxvm_hardware_board_base_dma_device_provider close_provider[NXVM_HARDWARE_BOARD_BASE_VDMA_CHANNEL_COUNT];
        void *device_owner[NXVM_HARDWARE_BOARD_BASE_VDMA_CHANNEL_COUNT];
        lib_uptr request_token;
        lib_bool page_ports_plain_scratch;
    } connect;
} nxvm_hardware_board_base_dma;
struct nxvm_hardware_board_base_dma_bus {
    nxvm_hardware_board_base_latch latch;
    nxvm_hardware_board_base_dma primary;
    nxvm_hardware_board_base_dma secondary;
};
#endif
