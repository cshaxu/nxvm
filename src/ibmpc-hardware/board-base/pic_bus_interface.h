#ifndef IBMPC_HARDWARE_BOARD_BASE_PIC_INTERFACE_H
#define IBMPC_HARDWARE_BOARD_BASE_PIC_INTERFACE_H
#include "lib/types/scalar_interface.h"
#include "x86-core-base/machine/port_interface.h"
#include "ibmpc-hardware/chips/pic8259/pic8259_interface.h"

typedef struct ibmpc_hardware_board_base_pic_bus ibmpc_hardware_board_base_pic_bus;
typedef struct ibmpc_hardware_board_base_pic_irq_source ibmpc_hardware_board_base_pic_irq_source;

/* Zero preserves the PC/AT cascaded pair; a selected single-PIC board omits
 * the slave's guest-visible port decode while retaining one private Core
 * owner. */
typedef enum ibmpc_hardware_board_base_pic_topology {
    IBMPC_HARDWARE_BOARD_BASE_PIC_TOPOLOGY_CASCADED = 0,
    IBMPC_HARDWARE_BOARD_BASE_PIC_TOPOLOGY_SINGLE = 1
} ibmpc_hardware_board_base_pic_topology;

/* Immutable board timing for already-pending IRQs released by an IMR write.
 * The 8259A remains the sole owner of IRR, IMR and interrupt selection. */
typedef struct ibmpc_hardware_board_base_pic_irq_timing {
    lib_u32 unmask_delivery_ticks[16];
} ibmpc_hardware_board_base_pic_irq_timing;

/* Serialized board construction/runtime access. The pair owns its endpoints
 * and every IRQ source lease; callers borrow handles until finalize. Core
 * copies the routes atomically. Stop dispatch before finalizing the pair;
 * Core attachment teardown may finalize immediately before discarding routes.
 * Failed construction publishes neither endpoint. Rebinding an existing source
 * reuses its lease, and requires the same pair and a quiescent/reset source. */
lib_status ibmpc_hardware_board_base_pic_initialize(ibmpc_hardware_board_base_pic_bus **out_master,
    ibmpc_hardware_board_base_pic_bus **out_slave, x86_core_base_machine_context *machine,
    ibmpc_hardware_board_base_pic_topology topology);
void ibmpc_hardware_board_base_pic_finalize(ibmpc_hardware_board_base_pic_bus *master, ibmpc_hardware_board_base_pic_bus *slave);
void ibmpc_hardware_board_base_pic_reset(ibmpc_hardware_board_base_pic_bus *master, ibmpc_hardware_board_base_pic_bus *slave);
void ibmpc_hardware_board_base_pic_refresh(ibmpc_hardware_board_base_pic_bus *master, ibmpc_hardware_board_base_pic_bus *slave);
/* Publish a pending cascade refresh in the existing pre-internal phase. */
void ibmpc_hardware_board_base_pic_refresh_pending(ibmpc_hardware_board_base_pic_bus *master,
    ibmpc_hardware_board_base_pic_bus *slave);
void ibmpc_hardware_board_base_pic_set_irq_timing(ibmpc_hardware_board_base_pic_bus *master,
    ibmpc_hardware_board_base_pic_bus *slave, const ibmpc_hardware_board_base_pic_irq_timing *timing);
void ibmpc_hardware_board_base_pic_advance(ibmpc_hardware_board_base_pic_bus *master,
    ibmpc_hardware_board_base_pic_bus *slave, lib_u64 elapsed_ticks);
lib_status ibmpc_hardware_board_base_pic_ticks_until_event(const ibmpc_hardware_board_base_pic_bus *master,
    const ibmpc_hardware_board_base_pic_bus *slave, lib_u64 *out_ticks);
lib_status ibmpc_hardware_board_base_pic_irq_source_bind(ibmpc_hardware_board_base_pic_irq_source **out_source,
    ibmpc_hardware_board_base_pic_bus *master, ibmpc_hardware_board_base_pic_bus *slave, lib_u8 irq);
void ibmpc_hardware_board_base_pic_irq_source_assert(ibmpc_hardware_board_base_pic_irq_source *source);
void ibmpc_hardware_board_base_pic_irq_source_deassert(ibmpc_hardware_board_base_pic_irq_source *source);
lib_bool ibmpc_hardware_board_base_pic_irq_source_is_asserted(const ibmpc_hardware_board_base_pic_irq_source *source);
void ibmpc_hardware_board_base_pic_timer_output(void *owner, lib_u8 asserted);
lib_u8 ibmpc_hardware_board_base_pic_scan_interrupt(ibmpc_hardware_board_base_pic_bus *master, ibmpc_hardware_board_base_pic_bus *slave);
lib_u8 ibmpc_hardware_board_base_pic_peek_interrupt(ibmpc_hardware_board_base_pic_bus *master, ibmpc_hardware_board_base_pic_bus *slave);
lib_u8 ibmpc_hardware_board_base_pic_get_interrupt(ibmpc_hardware_board_base_pic_bus *master, ibmpc_hardware_board_base_pic_bus *slave);

/* Register cycles share the port adapter's programming/refresh path. These
 * are guest-visible operations, not a chip/layout getter. Reads may poll/ack. */
lib_status ibmpc_hardware_board_base_pic_read_register(ibmpc_hardware_board_base_pic_bus *bus,
    lib_u8 selector, lib_u8 *out_value);
lib_status ibmpc_hardware_board_base_pic_capture_registers(const ibmpc_hardware_board_base_pic_bus *bus,
    ibmpc_hardware_chips_pic8259_register_state *out_state);
lib_status ibmpc_hardware_board_base_pic_write_register(ibmpc_hardware_board_base_pic_bus *bus,
    lib_u8 selector, lib_u8 value);

#endif
