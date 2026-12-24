#ifndef NXVM_BOARD_HDC_INTERFACE_H
#define NXVM_BOARD_HDC_INTERFACE_H

#include "nxvm-hardware/board-base/hdc_config_interface.h"
#include "nxvm-hardware/board-base/dma_bus_interface.h"
#include "nxvm-hardware/board-base/pic_bus_interface.h"
#include "x86-core-base/machine/port_interface.h"

typedef struct nxvm_board_hdc nxvm_board_hdc;

/* The board owns this opaque candidate through serialized Core teardown.
 * Configuration creates one controller. An unbound image is absent media, not controller
 * hotplug. The board publishes one set of port routes
 * through Core's sole route transaction. Provider callbacks borrow the handle
 * and cannot retain transfer scratch or survive destruction. */
lib_status nxvm_board_hdc_create(nxvm_board_hdc **out_hdc);
void nxvm_board_hdc_destroy(nxvm_board_hdc *hdc);
/* Construction rollback only, after the caller has revoked any published
 * Core routes. Keep the stable candidate address for a later valid attempt. */
void nxvm_board_hdc_clear_configuration(nxvm_board_hdc *hdc);
lib_status nxvm_board_hdc_configure(nxvm_board_hdc *hdc,
    const nxvm_board_media_registry *media_registry,
    nxvm_board_media_id media_id, nxvm_board_media_id slave_media_id,
    nxvm_board_pic_bus *pic_master, nxvm_board_pic_bus *pic_slave,
    const nxvm_board_hdc_config *config);
void nxvm_board_hdc_bind_dma_request(nxvm_board_hdc *hdc,
    const nxvm_board_dma_request_binding *binding,
    void (*request_assert)(void *owner,
        const nxvm_board_dma_request_binding *binding),
    void (*request_deassert)(void *owner,
        const nxvm_board_dma_request_binding *binding), void *owner);
const x86_core_machine_port_provider *nxvm_board_hdc_port_provider(void);
lib_status nxvm_board_hdc_service_ata_dma(nxvm_board_hdc *hdc, lib_u8 *staging, lib_size capacity,
    lib_status (*transfer)(void *context, lib_bool to_memory, lib_u8 *data, lib_u32 bytes),
    void *context, lib_bool *serviced);
void nxvm_board_hdc_reset(nxvm_board_hdc *hdc);
void nxvm_board_hdc_advance_at(nxvm_board_hdc *hdc, lib_u64 tick);
lib_status nxvm_board_hdc_next_due_tick(const nxvm_board_hdc *hdc,
    lib_u64 *out_due_tick);
lib_u8 nxvm_board_hdc_irq_pending(const nxvm_board_hdc *hdc);

#endif
