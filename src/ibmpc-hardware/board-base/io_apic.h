/* Copyright 2012-2026 Neko. */
#ifndef IBMPC_HARDWARE_BOARD_BASE_IO_APIC_H
#define IBMPC_HARDWARE_BOARD_BASE_IO_APIC_H
#include "ibmpc-hardware/board-base/pic_bus_interface.h"

struct ibmpc_hardware_board_base_io_apic;
lib_status ibmpc_hardware_board_base_io_apic_create(struct ibmpc_hardware_board_base_io_apic **out, x86_core_base_machine_context *machine);
lib_status ibmpc_hardware_board_base_io_apic_install(ibmpc_hardware_board_base_pic_bus *master, x86_core_base_machine_context *machine);
void ibmpc_hardware_board_base_io_apic_reset(struct ibmpc_hardware_board_base_io_apic *io);
void ibmpc_hardware_board_base_io_apic_line(struct ibmpc_hardware_board_base_io_apic *io, lib_u8 irq, lib_bool high);
lib_bool ibmpc_hardware_board_base_io_apic_isolated(const struct ibmpc_hardware_board_base_io_apic *io);

#endif
