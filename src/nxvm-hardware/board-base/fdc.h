/* Copyright 2012-2026 Neko. */
#ifndef NXVM_HARDWARE_BOARD_BASE_FDC_H
#define NXVM_HARDWARE_BOARD_BASE_FDC_H
#include "nxvm-hardware/board-base/fdc_interface.h"
#include "nxvm-hardware/board-base/dma_bus_interface.h"
#include "nxvm-hardware/board-base/pic_bus_interface.h"
#include "nxvm-hardware/board-base/fdc_observation_interface.h"
#include "x86-core-base/machine/port_interface.h"
#include "nxvm-hardware/chips/fdc8272/fdc8272_interface.h"

#define NXVM_HARDWARE_BOARD_BASE_DEVICE_FDC "Intel 8272A"

typedef struct {
    const nxvm_hardware_board_base_media_registry *media_registry;
    nxvm_hardware_board_base_fdc_drive_bindings drives;
    nxvm_hardware_board_base_dma_request_binding dma_request;
    nxvm_hardware_board_base_fdc_dma_request_operation dma_request_assert;
    nxvm_hardware_board_base_fdc_dma_request_operation dma_request_deassert;
    void *dma_request_owner;
    nxvm_hardware_board_base_pic_irq_source *irq_source;
    x86_core_base_machine_context *machine;
    nxvm_hardware_board_base_fdc_config config;
    nxvm_hardware_board_base_fdc_terminal_observation_provider observation_provider;
    lib_u64 observation_sequence;
} nxvm_hardware_board_base_fdc_connection;

typedef struct {
    lib_u8 dor, dir, ccr;
    lib_u64 observed_media_generation[NXVM_HARDWARE_BOARD_BASE_FDC_DRIVE_COUNT];
    lib_bool media_changed[NXVM_HARDWARE_BOARD_BASE_FDC_DRIVE_COUNT];
    lib_bool initial_media_baseline_pending;
} nxvm_hardware_board_base_fdc_board_data;

struct nxvm_hardware_board_base_fdc {
    nxvm_hardware_chips_fdc8272_device *chip;
    nxvm_hardware_board_base_fdc_board_data data;
    nxvm_hardware_board_base_fdc_connection connect;
    lib_u16 drive_cylinder[NXVM_HARDWARE_BOARD_BASE_FDC_DRIVE_COUNT];
};

/* digital input register bits */
#define NXVM_HARDWARE_BOARD_BASE_VFDC_DIR_HD 0x01 /* high density select */
#define NXVM_HARDWARE_BOARD_BASE_VFDC_DIR_DC 0x80 /* diskette change */

/* digital output register bits */
#define NXVM_HARDWARE_BOARD_BASE_VFDC_DOR_ME(id) (1 << ((id) + 4)) /* motor engine enable */
#define NXVM_HARDWARE_BOARD_BASE_VFDC_DOR_DS   0x03 /* drive select */
#define NXVM_HARDWARE_BOARD_BASE_VFDC_DOR_NRS  0x04 /* fdc enable(1) or hold(0) fdc at reset */
#define NXVM_HARDWARE_BOARD_BASE_VFDC_DOR_ENRQ 0x08 /* dma and i/o interface enabled */

/* Configuration control register data-rate select.  The 8272A-compatible
 * PC/AT route uses 500, 300 and 250 kbps; 1 Mbps is not admitted here. */
#define NXVM_HARDWARE_BOARD_BASE_VFDC_CCR_RATE_500 0x00u
#define NXVM_HARDWARE_BOARD_BASE_VFDC_CCR_RATE_300 0x01u
#define NXVM_HARDWARE_BOARD_BASE_VFDC_CCR_RATE_250 0x02u
#define NXVM_HARDWARE_BOARD_BASE_VFDC_CCR_RATE_MASK 0x03u

lib_status nxvm_hardware_board_base_fdc_connect(nxvm_hardware_board_base_fdc *fdc,
    const nxvm_hardware_board_base_media_registry *media_registry,
    const nxvm_hardware_board_base_fdc_drive_bindings *drives,
    const nxvm_hardware_board_base_dma_request_binding *dma_request,
    nxvm_hardware_board_base_fdc_dma_request_operation dma_request_assert,
    nxvm_hardware_board_base_fdc_dma_request_operation dma_request_deassert,
    void *dma_request_owner, nxvm_hardware_board_base_pic_bus *pic_master, nxvm_hardware_board_base_pic_bus *pic_slave,
    x86_core_base_machine_context *machine, const nxvm_hardware_board_base_fdc_config *config,
    const nxvm_hardware_board_base_fdc_terminal_observation_provider *observation_provider);
const nxvm_hardware_board_base_dma_channel_provider *nxvm_hardware_board_base_fdc_dma_provider(void);
lib_status nxvm_hardware_board_base_fdc_initialize(nxvm_hardware_board_base_fdc *fdc);
void nxvm_hardware_board_base_fdc_finalize(nxvm_hardware_board_base_fdc *fdc);

#endif
