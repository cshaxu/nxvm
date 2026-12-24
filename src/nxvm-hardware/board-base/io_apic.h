/* Copyright 2012-2026 Neko. */
#ifndef NXVM_BOARD_IO_APIC_H
#define NXVM_BOARD_IO_APIC_H
#include "nxvm-hardware/board-base/pic_bus_interface.h"

struct io_apic;
lib_status nxvm_io_apic_create(struct io_apic **out, x86_core_machine *machine);
lib_status nxvm_io_apic_install(nxvm_board_pic_bus *master, x86_core_machine *machine);
void nxvm_io_apic_reset(struct io_apic *io);
void nxvm_io_apic_line(struct io_apic *io, lib_u8 irq, lib_bool high);
lib_bool nxvm_io_apic_isolated(const struct io_apic *io);

#endif
