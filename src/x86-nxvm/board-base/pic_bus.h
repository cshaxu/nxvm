/* Copyright 2012-2026 Neko. */
#ifndef X86_NXVM_BOARD_PIC_BUS_H
#define X86_NXVM_BOARD_PIC_BUS_H
#include "lib/types/types_interface.h"
#include "x86-nxvm/chips/pic8259/pic8259_interface.h"
#include "x86-nxvm/board-base/pic_bus_interface.h"
#include "x86-core-base/machine/port_interface.h"

/* Board endpoint, not chip state. Multiple source leases resolve to one input.
 * Pair links belong to this board adapter and never enter the shared chip. */
struct x86_nxvm_board_pic_bus {
    x86_pic *device;
    struct io_apic *io;
    struct x86_nxvm_board_pic_bus *master;
    struct x86_nxvm_board_pic_bus *slave;
    lib_u8 levels;
    /* Sources beyond the first assertion on each input line. */
    lib_u8 additional_sources[8];
    lib_bool refresh_due; /* Consumed in the next pre-internal Board phase. */
    x86_nxvm_board_pic_irq_source *sources;
};

struct x86_nxvm_board_pic_irq_source {
    x86_nxvm_board_pic_bus *master;
    x86_nxvm_board_pic_bus *slave;
    lib_u8 irq;
    lib_bool asserted;
    x86_nxvm_board_pic_irq_source *next;
};

lib_status x86_nxvm_io_apic_install(x86_nxvm_board_pic_bus *master, x86_core_machine *machine);
void x86_nxvm_io_apic_reset(struct io_apic *io);
void x86_nxvm_io_apic_line(struct io_apic *io, lib_u8 irq, lib_bool high);
lib_bool x86_nxvm_io_apic_isolated(const struct io_apic *io);

#endif
