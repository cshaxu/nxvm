/* Copyright 2012-2026 Neko. */
#ifndef NXVM_HARDWARE_BOARD_BASE_FDC_INTERFACE_H
#define NXVM_HARDWARE_BOARD_BASE_FDC_INTERFACE_H

#include "nxvm-hardware/board-base/fdc_config_interface.h"
#include "nxvm-hardware/board-base/fdc_observation_interface.h"
#include "nxvm-hardware/board-base/pic_bus_interface.h"
#include "x86-core-base/machine/port_interface.h"

typedef struct nxvm_hardware_board_base_fdc nxvm_hardware_board_base_fdc;
typedef void (*nxvm_hardware_board_base_fdc_dma_request_operation)(void *owner,
    const nxvm_hardware_board_base_dma_request_binding *binding);

/* A construction candidate starts without routes or a chip. Its stable
 * address can be bound to DMA before the frozen drive topology is applied.
 * The board owns it until serialized Core teardown; failed configuration
 * leaves that candidate reusable. No callback may outlive destruction. */
lib_status nxvm_hardware_board_base_fdc_create(nxvm_hardware_board_base_fdc **out_fdc);
void nxvm_hardware_board_base_fdc_destroy(nxvm_hardware_board_base_fdc *fdc);
lib_status nxvm_hardware_board_base_fdc_configure(nxvm_hardware_board_base_fdc *fdc,
    const nxvm_hardware_board_base_media_registry *media_registry,
    const nxvm_hardware_board_base_fdc_drive_bindings *drives,
    const nxvm_hardware_board_base_dma_request_binding *dma_request,
    nxvm_hardware_board_base_fdc_dma_request_operation request_assert,
    nxvm_hardware_board_base_fdc_dma_request_operation request_deassert,
    void *request_owner, nxvm_hardware_board_base_pic_bus *pic_master,
    nxvm_hardware_board_base_pic_bus *pic_slave, x86_core_base_machine_context *machine,
    const nxvm_hardware_board_base_fdc_config *config,
    const nxvm_hardware_board_base_fdc_terminal_observation_provider *observation_provider);
const nxvm_hardware_board_base_dma_channel_provider *nxvm_hardware_board_base_fdc_dma_provider(void);
void nxvm_hardware_board_base_fdc_reset(nxvm_hardware_board_base_fdc *fdc);
void nxvm_hardware_board_base_fdc_advance_at(nxvm_hardware_board_base_fdc *fdc, lib_u64 tick);
lib_status nxvm_hardware_board_base_fdc_next_due_tick(const nxvm_hardware_board_base_fdc *fdc,
    lib_u64 *out_due_tick);
void nxvm_hardware_board_base_fdc_refresh(nxvm_hardware_board_base_fdc *fdc);

#endif
