/* Copyright 2012-2026 Neko. */
#ifndef X86_NXVM_BOARD_IO_APIC_H
#define X86_NXVM_BOARD_IO_APIC_H
#include "x86-nxvm/board-base/pic_bus_interface.h"

struct io_apic;
lib_status x86_nxvm_io_apic_create(struct io_apic **out, x86_core_machine *machine);
lib_status x86_nxvm_io_apic_install(x86_nxvm_board_pic_bus *master, x86_core_machine *machine);
void x86_nxvm_io_apic_reset(struct io_apic *io);
void x86_nxvm_io_apic_line(struct io_apic *io, lib_u8 irq, lib_bool high);
lib_bool x86_nxvm_io_apic_isolated(const struct io_apic *io);

#endif
