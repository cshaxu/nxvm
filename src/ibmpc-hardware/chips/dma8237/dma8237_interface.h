/* Copyright 2012-2026 Neko. */
#ifndef IBMPC_HARDWARE_CHIPS_DMA8237_DMA8237_INTERFACE_H
#define IBMPC_HARDWARE_CHIPS_DMA8237_DMA8237_INTERFACE_H
#include "lib/types/scalar_interface.h"

typedef struct ibmpc_hardware_chips_dma8237_device ibmpc_hardware_chips_dma8237_device;

typedef enum ibmpc_hardware_chips_dma8237_cycle {
    IBMPC_HARDWARE_CHIPS_DMA8237_VERIFY,
    IBMPC_HARDWARE_CHIPS_DMA8237_DEVICE_TO_MEMORY,
    IBMPC_HARDWARE_CHIPS_DMA8237_MEMORY_TO_DEVICE,
    IBMPC_HARDWARE_CHIPS_DMA8237_MEMORY_READ,
    IBMPC_HARDWARE_CHIPS_DMA8237_MEMORY_WRITE
} ibmpc_hardware_chips_dma8237_cycle;

/* A provider implements one physical cycle. Address is the controller's local
 * 16-bit address; width/page expansion belongs to the board. byte is used only
 * by MEMORY_READ/WRITE, never a pointer into controller state. */
typedef struct ibmpc_hardware_chips_dma8237_bus {
    lib_status (*cycle)(void *context, ibmpc_hardware_chips_dma8237_cycle kind, lib_u8 channel,
        lib_u16 address, lib_u8 *byte);
    void (*terminal)(void *context, lib_u8 channel);
    void *context;
} ibmpc_hardware_chips_dma8237_bus;

typedef struct ibmpc_hardware_chips_dma8237_signals {
    lib_u8 requests;
    lib_u8 active_channel; /* 4 means no active grant. */
    lib_bool enabled;
} ibmpc_hardware_chips_dma8237_signals;

/* One execution owner. No peer, physical memory, port map or host resources.
 * Providers may change request/EOP inputs but not recursively advance/reset
 * or destroy this controller. Stop all callers before destruction. */
lib_status ibmpc_hardware_chips_dma8237_create(ibmpc_hardware_chips_dma8237_device **out_dma);
void ibmpc_hardware_chips_dma8237_destroy(ibmpc_hardware_chips_dma8237_device *dma);
void ibmpc_hardware_chips_dma8237_reset(ibmpc_hardware_chips_dma8237_device *dma);
/* Selectors are the sixteen chip register addresses, not PC port numbers.
 * Undefined reads preserve *io_value. Status reads clear terminal-count bits. */
void ibmpc_hardware_chips_dma8237_read_register(ibmpc_hardware_chips_dma8237_device *dma, lib_u8 selector, lib_u8 *io_value);
void ibmpc_hardware_chips_dma8237_write_register(ibmpc_hardware_chips_dma8237_device *dma, lib_u8 selector, lib_u8 value);
void ibmpc_hardware_chips_dma8237_set_request(ibmpc_hardware_chips_dma8237_device *dma, lib_u8 channel, lib_bool asserted);
void ibmpc_hardware_chips_dma8237_terminate(ibmpc_hardware_chips_dma8237_device *dma);
ibmpc_hardware_chips_dma8237_signals ibmpc_hardware_chips_dma8237_get_signals(const ibmpc_hardware_chips_dma8237_device *dma);
/* Select from board-resolved candidates using this chip's priority. Returns
 * 4 when none. Grant starts service but never performs the first transfer. */
lib_u8 ibmpc_hardware_chips_dma8237_select(const ibmpc_hardware_chips_dma8237_device *dma, lib_u8 requests);
/* cascade marks a board-delegated grant: no local transfer is advanced; its
 * priority slot is consumed on grant. Release it when downstream service ends. */
void ibmpc_hardware_chips_dma8237_grant(ibmpc_hardware_chips_dma8237_device *dma, lib_u8 channel, lib_bool cascade);
void ibmpc_hardware_chips_dma8237_release(ibmpc_hardware_chips_dma8237_device *dma);
/* Advance exactly one input clock of an existing grant. The scoped provider
 * is not retained. Failure releases service without committing address/count. */
void ibmpc_hardware_chips_dma8237_advance(ibmpc_hardware_chips_dma8237_device *dma, const ibmpc_hardware_chips_dma8237_bus *bus);
#endif
