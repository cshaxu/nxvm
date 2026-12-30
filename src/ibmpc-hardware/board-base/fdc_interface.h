/* Copyright 2012-2026 Neko. */
#ifndef IBMPC_HARDWARE_BOARD_BASE_FDC_INTERFACE_H
#define IBMPC_HARDWARE_BOARD_BASE_FDC_INTERFACE_H

#include "ibmpc-hardware/board-base/fdc_config_interface.h"
#include "ibmpc-hardware/board-base/fdc_observation_interface.h"
#include "ibmpc-hardware/board-base/pic_bus_interface.h"
#include "x86-core-base/machine/port_interface.h"

typedef struct ibmpc_hardware_board_base_fdc ibmpc_hardware_board_base_fdc;
typedef void (*ibmpc_hardware_board_base_fdc_dma_request_operation)(void *owner,
    const ibmpc_hardware_board_base_dma_request_binding *binding);

/* A construction candidate starts without routes or a chip. Its stable
 * address can be bound to DMA before the frozen drive topology is applied.
 * The board owns it until serialized Core teardown; failed configuration
 * leaves that candidate reusable. No callback may outlive destruction. */
lib_status ibmpc_hardware_board_base_fdc_create(ibmpc_hardware_board_base_fdc **out_fdc);
void ibmpc_hardware_board_base_fdc_destroy(ibmpc_hardware_board_base_fdc *fdc);
lib_status ibmpc_hardware_board_base_fdc_configure(ibmpc_hardware_board_base_fdc *fdc,
    const ibmpc_hardware_board_base_media_registry *media_registry,
    const ibmpc_hardware_board_base_fdc_drive_bindings *drives,
    const ibmpc_hardware_board_base_dma_request_binding *dma_request,
    ibmpc_hardware_board_base_fdc_dma_request_operation request_assert,
    ibmpc_hardware_board_base_fdc_dma_request_operation request_deassert,
    void *request_owner, ibmpc_hardware_board_base_pic_bus *pic_master,
    ibmpc_hardware_board_base_pic_bus *pic_slave, x86_core_base_machine_context *machine,
    const ibmpc_hardware_board_base_fdc_config *config,
    const ibmpc_hardware_board_base_fdc_terminal_observation_provider *observation_provider);
const ibmpc_hardware_board_base_dma_channel_provider *ibmpc_hardware_board_base_fdc_dma_provider(void);
void ibmpc_hardware_board_base_fdc_reset(ibmpc_hardware_board_base_fdc *fdc);
void ibmpc_hardware_board_base_fdc_advance_at(ibmpc_hardware_board_base_fdc *fdc, lib_u64 tick);
lib_status ibmpc_hardware_board_base_fdc_next_due_tick(const ibmpc_hardware_board_base_fdc *fdc,
    lib_u64 *out_due_tick);
void ibmpc_hardware_board_base_fdc_refresh(ibmpc_hardware_board_base_fdc *fdc);

#endif
