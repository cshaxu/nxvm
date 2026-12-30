/* Copyright 2012-2026 Neko. */
#ifndef IBMPC_HARDWARE_BOARD_BASE_PIC_BUS_H
#define IBMPC_HARDWARE_BOARD_BASE_PIC_BUS_H
#include "lib/types/scalar_interface.h"
#include "ibmpc-hardware/chips/pic8259/pic8259_interface.h"
#include "ibmpc-hardware/board-base/pic_bus_interface.h"
#include "x86-core-base/machine/port_interface.h"

/* Board endpoint, not chip state. Multiple source leases resolve to one input.
 * Pair links belong to this board adapter and never enter the shared chip. */
struct ibmpc_hardware_board_base_pic_bus {
    ibmpc_hardware_chips_pic8259_device *device;
    struct ibmpc_hardware_board_base_io_apic *io;
    struct ibmpc_hardware_board_base_pic_bus *master;
    struct ibmpc_hardware_board_base_pic_bus *slave;
    lib_u8 levels;
    /* Sources beyond the first assertion on each input line. */
    lib_u8 additional_sources[8];
    lib_bool refresh_due; /* Consumed in the next pre-internal Board phase. */
    ibmpc_hardware_board_base_pic_irq_source *sources;
};

struct ibmpc_hardware_board_base_pic_irq_source {
    ibmpc_hardware_board_base_pic_bus *master;
    ibmpc_hardware_board_base_pic_bus *slave;
    lib_u8 irq;
    lib_bool asserted;
    ibmpc_hardware_board_base_pic_irq_source *next;
};

#endif
