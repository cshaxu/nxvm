#ifndef NXVM_HARDWARE_BOARD_BASE_PIC_INTERFACE_H
#define NXVM_HARDWARE_BOARD_BASE_PIC_INTERFACE_H
#include "lib/types/scalar_interface.h"
#include "x86-core-base/machine/port_interface.h"
#include "nxvm-hardware/chips/pic8259/pic8259_interface.h"

typedef struct nxvm_hardware_board_base_pic_bus nxvm_hardware_board_base_pic_bus;
typedef struct nxvm_hardware_board_base_pic_irq_source nxvm_hardware_board_base_pic_irq_source;

/* Zero preserves the PC/AT cascaded pair; a selected single-PIC board omits
 * the slave's guest-visible port decode while retaining one private Core
 * owner. */
typedef enum nxvm_hardware_board_base_pic_topology {
    NXVM_HARDWARE_BOARD_BASE_PIC_TOPOLOGY_CASCADED = 0,
    NXVM_HARDWARE_BOARD_BASE_PIC_TOPOLOGY_SINGLE = 1
} nxvm_hardware_board_base_pic_topology;

/* Immutable board timing for already-pending IRQs released by an IMR write.
 * The 8259A remains the sole owner of IRR, IMR and interrupt selection. */
typedef struct nxvm_hardware_board_base_pic_irq_timing {
    lib_u32 unmask_delivery_ticks[16];
} nxvm_hardware_board_base_pic_irq_timing;

/* Serialized board construction/runtime access. The pair owns its endpoints
 * and every IRQ source lease; callers borrow handles until finalize. Core
 * copies the routes atomically. Stop dispatch before finalizing the pair;
 * Core attachment teardown may finalize immediately before discarding routes.
 * Failed construction publishes neither endpoint. Rebinding an existing source
 * reuses its lease, and requires the same pair and a quiescent/reset source. */
lib_status nxvm_hardware_board_base_pic_initialize(nxvm_hardware_board_base_pic_bus **out_master,
    nxvm_hardware_board_base_pic_bus **out_slave, x86_core_base_machine_context *machine,
    nxvm_hardware_board_base_pic_topology topology);
void nxvm_hardware_board_base_pic_finalize(nxvm_hardware_board_base_pic_bus *master, nxvm_hardware_board_base_pic_bus *slave);
void nxvm_hardware_board_base_pic_reset(nxvm_hardware_board_base_pic_bus *master, nxvm_hardware_board_base_pic_bus *slave);
void nxvm_hardware_board_base_pic_refresh(nxvm_hardware_board_base_pic_bus *master, nxvm_hardware_board_base_pic_bus *slave);
/* Publish a pending cascade refresh in the existing pre-internal phase. */
void nxvm_hardware_board_base_pic_refresh_pending(nxvm_hardware_board_base_pic_bus *master,
    nxvm_hardware_board_base_pic_bus *slave);
void nxvm_hardware_board_base_pic_set_irq_timing(nxvm_hardware_board_base_pic_bus *master,
    nxvm_hardware_board_base_pic_bus *slave, const nxvm_hardware_board_base_pic_irq_timing *timing);
void nxvm_hardware_board_base_pic_advance(nxvm_hardware_board_base_pic_bus *master,
    nxvm_hardware_board_base_pic_bus *slave, lib_u64 elapsed_ticks);
lib_status nxvm_hardware_board_base_pic_ticks_until_event(const nxvm_hardware_board_base_pic_bus *master,
    const nxvm_hardware_board_base_pic_bus *slave, lib_u64 *out_ticks);
lib_status nxvm_hardware_board_base_pic_irq_source_bind(nxvm_hardware_board_base_pic_irq_source **out_source,
    nxvm_hardware_board_base_pic_bus *master, nxvm_hardware_board_base_pic_bus *slave, lib_u8 irq);
void nxvm_hardware_board_base_pic_irq_source_assert(nxvm_hardware_board_base_pic_irq_source *source);
void nxvm_hardware_board_base_pic_irq_source_deassert(nxvm_hardware_board_base_pic_irq_source *source);
lib_bool nxvm_hardware_board_base_pic_irq_source_is_asserted(const nxvm_hardware_board_base_pic_irq_source *source);
void nxvm_hardware_board_base_pic_timer_output(void *owner, lib_u8 asserted);
lib_u8 nxvm_hardware_board_base_pic_scan_interrupt(nxvm_hardware_board_base_pic_bus *master, nxvm_hardware_board_base_pic_bus *slave);
lib_u8 nxvm_hardware_board_base_pic_peek_interrupt(nxvm_hardware_board_base_pic_bus *master, nxvm_hardware_board_base_pic_bus *slave);
lib_u8 nxvm_hardware_board_base_pic_get_interrupt(nxvm_hardware_board_base_pic_bus *master, nxvm_hardware_board_base_pic_bus *slave);

/* Register cycles share the port adapter's programming/refresh path. These
 * are guest-visible operations, not a chip/layout getter. Reads may poll/ack. */
lib_status nxvm_hardware_board_base_pic_read_register(nxvm_hardware_board_base_pic_bus *bus,
    lib_u8 selector, lib_u8 *out_value);
lib_status nxvm_hardware_board_base_pic_capture_registers(const nxvm_hardware_board_base_pic_bus *bus,
    nxvm_hardware_chips_pic8259_register_state *out_state);
lib_status nxvm_hardware_board_base_pic_write_register(nxvm_hardware_board_base_pic_bus *bus,
    lib_u8 selector, lib_u8 value);

#endif
