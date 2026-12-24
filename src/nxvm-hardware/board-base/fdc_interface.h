/* Copyright 2012-2026 Neko. */
#ifndef NXVM_BOARD_FDC_INTERFACE_H
#define NXVM_BOARD_FDC_INTERFACE_H

#include "nxvm-hardware/board-base/fdc_config_interface.h"
#include "nxvm-hardware/board-base/fdc_observation_interface.h"
#include "nxvm-hardware/board-base/pic_bus_interface.h"
#include "x86-core-base/machine/port_interface.h"

typedef struct nxvm_board_fdc nxvm_board_fdc;
typedef void (*nxvm_board_fdc_dma_request_operation)(void *owner,
    const nxvm_board_dma_request_binding *binding);

/* A construction candidate starts without routes or a chip. Its stable
 * address can be bound to DMA before the frozen drive topology is applied.
 * The board owns it until serialized Core teardown; failed configuration
 * leaves that candidate reusable. No callback may outlive destruction. */
lib_status nxvm_board_fdc_create(nxvm_board_fdc **out_fdc);
void nxvm_board_fdc_destroy(nxvm_board_fdc *fdc);
lib_status nxvm_board_fdc_configure(nxvm_board_fdc *fdc,
    const nxvm_board_media_registry *media_registry,
    const nxvm_board_fdc_drive_bindings *drives,
    const nxvm_board_dma_request_binding *dma_request,
    nxvm_board_fdc_dma_request_operation request_assert,
    nxvm_board_fdc_dma_request_operation request_deassert,
    void *request_owner, nxvm_board_pic_bus *pic_master,
    nxvm_board_pic_bus *pic_slave, x86_core_machine *machine,
    const nxvm_board_fdc_config *config,
    const nxvm_board_fdc_terminal_observation_provider *observation_provider);
const nxvm_board_dma_channel_provider *nxvm_board_fdc_dma_provider(void);
void nxvm_board_fdc_reset(nxvm_board_fdc *fdc);
void nxvm_board_fdc_advance_at(nxvm_board_fdc *fdc, lib_u64 tick);
lib_status nxvm_board_fdc_next_due_tick(const nxvm_board_fdc *fdc,
    lib_u64 *out_due_tick);
void nxvm_board_fdc_refresh(nxvm_board_fdc *fdc);

#endif
