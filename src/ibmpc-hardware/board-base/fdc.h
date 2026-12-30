/* Copyright 2012-2026 Neko. */
#ifndef IBMPC_HARDWARE_BOARD_BASE_FDC_H
#define IBMPC_HARDWARE_BOARD_BASE_FDC_H
#include "ibmpc-hardware/board-base/fdc_interface.h"
#include "ibmpc-hardware/board-base/dma_bus_interface.h"
#include "ibmpc-hardware/board-base/pic_bus_interface.h"
#include "ibmpc-hardware/board-base/fdc_observation_interface.h"
#include "x86-core-base/machine/port_interface.h"
#include "ibmpc-hardware/chips/fdc8272/fdc8272_interface.h"

#define IBMPC_HARDWARE_BOARD_BASE_DEVICE_FDC "Intel 8272A"

typedef struct {
    const ibmpc_hardware_board_base_media_registry *media_registry;
    ibmpc_hardware_board_base_fdc_drive_bindings drives;
    ibmpc_hardware_board_base_dma_request_binding dma_request;
    ibmpc_hardware_board_base_fdc_dma_request_operation dma_request_assert;
    ibmpc_hardware_board_base_fdc_dma_request_operation dma_request_deassert;
    void *dma_request_owner;
    ibmpc_hardware_board_base_pic_irq_source *irq_source;
    x86_core_base_machine_context *machine;
    ibmpc_hardware_board_base_fdc_config config;
    ibmpc_hardware_board_base_fdc_terminal_observation_provider observation_provider;
    lib_u64 observation_sequence;
} ibmpc_hardware_board_base_fdc_connection;

typedef struct {
    lib_u8 dor, dir, ccr;
    lib_u64 observed_media_generation[IBMPC_HARDWARE_BOARD_BASE_FDC_DRIVE_COUNT];
    lib_bool media_changed[IBMPC_HARDWARE_BOARD_BASE_FDC_DRIVE_COUNT];
    lib_bool initial_media_baseline_pending;
} ibmpc_hardware_board_base_fdc_board_data;

struct ibmpc_hardware_board_base_fdc {
    ibmpc_hardware_chips_fdc8272_device *chip;
    ibmpc_hardware_board_base_fdc_board_data data;
    ibmpc_hardware_board_base_fdc_connection connect;
    lib_u16 drive_cylinder[IBMPC_HARDWARE_BOARD_BASE_FDC_DRIVE_COUNT];
};

/* digital input register bits */
#define IBMPC_HARDWARE_BOARD_BASE_VFDC_DIR_HD 0x01 /* high density select */
#define IBMPC_HARDWARE_BOARD_BASE_VFDC_DIR_DC 0x80 /* diskette change */

/* digital output register bits */
#define IBMPC_HARDWARE_BOARD_BASE_VFDC_DOR_ME(id) (1 << ((id) + 4)) /* motor engine enable */
#define IBMPC_HARDWARE_BOARD_BASE_VFDC_DOR_DS   0x03 /* drive select */
#define IBMPC_HARDWARE_BOARD_BASE_VFDC_DOR_NRS  0x04 /* fdc enable(1) or hold(0) fdc at reset */
#define IBMPC_HARDWARE_BOARD_BASE_VFDC_DOR_ENRQ 0x08 /* dma and i/o interface enabled */

/* Configuration control register data-rate select.  The 8272A-compatible
 * PC/AT route uses 500, 300 and 250 kbps; 1 Mbps is not admitted here. */
#define IBMPC_HARDWARE_BOARD_BASE_VFDC_CCR_RATE_500 0x00u
#define IBMPC_HARDWARE_BOARD_BASE_VFDC_CCR_RATE_300 0x01u
#define IBMPC_HARDWARE_BOARD_BASE_VFDC_CCR_RATE_250 0x02u
#define IBMPC_HARDWARE_BOARD_BASE_VFDC_CCR_RATE_MASK 0x03u

lib_status ibmpc_hardware_board_base_fdc_connect(ibmpc_hardware_board_base_fdc *fdc,
    const ibmpc_hardware_board_base_media_registry *media_registry,
    const ibmpc_hardware_board_base_fdc_drive_bindings *drives,
    const ibmpc_hardware_board_base_dma_request_binding *dma_request,
    ibmpc_hardware_board_base_fdc_dma_request_operation dma_request_assert,
    ibmpc_hardware_board_base_fdc_dma_request_operation dma_request_deassert,
    void *dma_request_owner, ibmpc_hardware_board_base_pic_bus *pic_master, ibmpc_hardware_board_base_pic_bus *pic_slave,
    x86_core_base_machine_context *machine, const ibmpc_hardware_board_base_fdc_config *config,
    const ibmpc_hardware_board_base_fdc_terminal_observation_provider *observation_provider);
const ibmpc_hardware_board_base_dma_channel_provider *ibmpc_hardware_board_base_fdc_dma_provider(void);
lib_status ibmpc_hardware_board_base_fdc_initialize(ibmpc_hardware_board_base_fdc *fdc);
void ibmpc_hardware_board_base_fdc_finalize(ibmpc_hardware_board_base_fdc *fdc);

#endif
