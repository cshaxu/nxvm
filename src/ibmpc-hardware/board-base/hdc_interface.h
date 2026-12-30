#ifndef IBMPC_HARDWARE_BOARD_BASE_HDC_INTERFACE_H
#define IBMPC_HARDWARE_BOARD_BASE_HDC_INTERFACE_H

#include "ibmpc-hardware/board-base/hdc_config_interface.h"
#include "ibmpc-hardware/board-base/dma_bus_interface.h"
#include "ibmpc-hardware/board-base/pic_bus_interface.h"
#include "x86-core-base/machine/port_interface.h"

typedef struct ibmpc_hardware_board_base_hdc ibmpc_hardware_board_base_hdc;

/* The board owns this opaque candidate through serialized Core teardown.
 * Configuration creates one controller. An unbound image is absent media, not controller
 * hotplug. The board publishes one set of port routes
 * through Core's sole route transaction. Provider callbacks borrow the handle
 * and cannot retain transfer scratch or survive destruction. */
lib_status ibmpc_hardware_board_base_hdc_create(ibmpc_hardware_board_base_hdc **out_hdc);
void ibmpc_hardware_board_base_hdc_destroy(ibmpc_hardware_board_base_hdc *hdc);
/* Construction rollback only, after the caller has revoked any published
 * Core routes. Keep the stable candidate address for a later valid attempt. */
void ibmpc_hardware_board_base_hdc_clear_configuration(ibmpc_hardware_board_base_hdc *hdc);
lib_status ibmpc_hardware_board_base_hdc_configure(ibmpc_hardware_board_base_hdc *hdc,
    const ibmpc_hardware_board_base_media_registry *media_registry,
    ibmpc_hardware_board_base_media_id media_id, ibmpc_hardware_board_base_media_id slave_media_id,
    ibmpc_hardware_board_base_pic_bus *pic_master, ibmpc_hardware_board_base_pic_bus *pic_slave,
    const ibmpc_hardware_board_base_hdc_config *config);
void ibmpc_hardware_board_base_hdc_bind_dma_request(ibmpc_hardware_board_base_hdc *hdc,
    const ibmpc_hardware_board_base_dma_request_binding *binding,
    void (*request_assert)(void *owner,
        const ibmpc_hardware_board_base_dma_request_binding *binding),
    void (*request_deassert)(void *owner,
        const ibmpc_hardware_board_base_dma_request_binding *binding), void *owner);
const x86_core_base_machine_port_provider *ibmpc_hardware_board_base_hdc_port_provider(void);
lib_status ibmpc_hardware_board_base_hdc_service_ata_dma(ibmpc_hardware_board_base_hdc *hdc, lib_u8 *staging, lib_size capacity,
    lib_status (*transfer)(void *context, lib_bool to_memory, lib_u8 *data, lib_u32 bytes),
    void *context, lib_bool *serviced);
void ibmpc_hardware_board_base_hdc_reset(ibmpc_hardware_board_base_hdc *hdc);
void ibmpc_hardware_board_base_hdc_advance_at(ibmpc_hardware_board_base_hdc *hdc, lib_u64 tick);
lib_status ibmpc_hardware_board_base_hdc_next_due_tick(const ibmpc_hardware_board_base_hdc *hdc,
    lib_u64 *out_due_tick);
lib_u8 ibmpc_hardware_board_base_hdc_irq_pending(const ibmpc_hardware_board_base_hdc *hdc);

#endif
