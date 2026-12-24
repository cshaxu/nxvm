/* Copyright 2012-2026 Neko. */
#ifndef NXVM_HARDWARE_BOARD_BASE_IO_APIC_H
#define NXVM_HARDWARE_BOARD_BASE_IO_APIC_H
#include "nxvm-hardware/board-base/pic_bus_interface.h"

struct nxvm_hardware_board_base_io_apic;
lib_status nxvm_hardware_board_base_io_apic_create(struct nxvm_hardware_board_base_io_apic **out, x86_core_base_machine_context *machine);
lib_status nxvm_hardware_board_base_io_apic_install(nxvm_hardware_board_base_pic_bus *master, x86_core_base_machine_context *machine);
void nxvm_hardware_board_base_io_apic_reset(struct nxvm_hardware_board_base_io_apic *io);
void nxvm_hardware_board_base_io_apic_line(struct nxvm_hardware_board_base_io_apic *io, lib_u8 irq, lib_bool high);
lib_bool nxvm_hardware_board_base_io_apic_isolated(const struct nxvm_hardware_board_base_io_apic *io);

#endif
