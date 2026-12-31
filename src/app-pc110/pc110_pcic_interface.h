/* Copyright 2012-2026 Neko. */
#ifndef APP_PC110_PCIC_INTERFACE_H
#define APP_PC110_PCIC_INTERFACE_H

#include "x86-core-base/machine/machine_interface.h"
#include "ibmpc-hardware/board-base/pic_bus_interface.h"
#include "ibmpc-hardware/chips/rb5c396/rb5c396_interface.h"
#include "lib/storage/medium_interface.h"
#include "app-pc110/pc110_firmware_interface.h"

typedef struct app_pc110_pcic {
    ibmpc_hardware_chips_rb5c396_device *controller;
    ibmpc_hardware_board_base_pic_bus *master;
    ibmpc_hardware_board_base_pic_bus *slave;
    ibmpc_hardware_board_base_pic_irq_source *irq[IBMPC_HARDWARE_CHIPS_RB5C396_SLOT_COUNT];
    ibmpc_hardware_board_base_pic_irq_source *io_irq[IBMPC_HARDWARE_CHIPS_RB5C396_SLOT_COUNT];
    lib_u8 selected_irq[IBMPC_HARDWARE_CHIPS_RB5C396_SLOT_COUNT];
    lib_u8 selected_io_irq[IBMPC_HARDWARE_CHIPS_RB5C396_SLOT_COUNT];
    app_pc110_firmware *firmware;
    lib_bool resume_button;
    lib_bool resume_signal;
    x86_core_base_machine_context *machine;
    lib_storage_medium *common[IBMPC_HARDWARE_CHIPS_RB5C396_SLOT_COUNT];
    lib_storage_medium *attribute[IBMPC_HARDWARE_CHIPS_RB5C396_SLOT_COUNT];
    lib_bool readonly[IBMPC_HARDWARE_CHIPS_RB5C396_SLOT_COUNT];
    lib_u32 range_first;
    lib_size range_bytes;
} app_pc110_pcic;

lib_status app_pc110_pcic_initialize(app_pc110_pcic *pcic, ibmpc_hardware_chips_rb5c396_device *controller,
    ibmpc_hardware_board_base_pic_bus *master, ibmpc_hardware_board_base_pic_bus *slave);
lib_status app_pc110_pcic_set_slot_inputs(app_pc110_pcic *pcic, lib_u8 slot,
    const ibmpc_hardware_chips_rb5c396_slot_inputs *inputs);
lib_status app_pc110_pcic_set_resume_button(app_pc110_pcic *pcic, lib_bool asserted);
void app_pc110_pcic_reset(app_pc110_pcic *pcic);
lib_status app_pc110_pcic_install_routes(x86_core_base_machine_context *machine,
    app_pc110_pcic *pcic);
/* The caller owns both medium leases and detaches them before destruction. */
lib_status app_pc110_pcic_set_memory_card(app_pc110_pcic *pcic, lib_u8 slot,
    lib_storage_medium *common, lib_storage_medium *attribute, lib_bool readonly);

#endif
