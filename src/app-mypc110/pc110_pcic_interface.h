/* Copyright 2012-2026 Neko. */
#ifndef APP_MYPC110_PCIC_INTERFACE_H
#define APP_MYPC110_PCIC_INTERFACE_H

#include "x86-core-base/machine/machine_interface.h"
#include "nxvm-hardware/board-base/pic_bus_interface.h"
#include "nxvm-hardware/chips/rb5c396/rb5c396_interface.h"
#include "lib/storage/medium_interface.h"
#include "app-mypc110/pc110_firmware_interface.h"

typedef struct app_mypc110_pcic {
    nxvm_hardware_chips_rb5c396_device *controller;
    nxvm_hardware_board_base_pic_bus *master;
    nxvm_hardware_board_base_pic_bus *slave;
    nxvm_hardware_board_base_pic_irq_source *irq[NXVM_HARDWARE_CHIPS_RB5C396_SLOT_COUNT];
    nxvm_hardware_board_base_pic_irq_source *io_irq[NXVM_HARDWARE_CHIPS_RB5C396_SLOT_COUNT];
    lib_u8 selected_irq[NXVM_HARDWARE_CHIPS_RB5C396_SLOT_COUNT];
    lib_u8 selected_io_irq[NXVM_HARDWARE_CHIPS_RB5C396_SLOT_COUNT];
    app_mypc110_firmware *firmware;
    lib_bool resume_button;
    lib_bool resume_signal;
    x86_core_base_machine_context *machine;
    lib_storage_medium *common[NXVM_HARDWARE_CHIPS_RB5C396_SLOT_COUNT];
    lib_storage_medium *attribute[NXVM_HARDWARE_CHIPS_RB5C396_SLOT_COUNT];
    lib_bool readonly[NXVM_HARDWARE_CHIPS_RB5C396_SLOT_COUNT];
    lib_u32 range_first;
    lib_size range_bytes;
} app_mypc110_pcic;

lib_status app_mypc110_pcic_initialize(app_mypc110_pcic *pcic, nxvm_hardware_chips_rb5c396_device *controller,
    nxvm_hardware_board_base_pic_bus *master, nxvm_hardware_board_base_pic_bus *slave);
lib_status app_mypc110_pcic_set_slot_inputs(app_mypc110_pcic *pcic, lib_u8 slot,
    const nxvm_hardware_chips_rb5c396_slot_inputs *inputs);
lib_status app_mypc110_pcic_set_resume_button(app_mypc110_pcic *pcic, lib_bool asserted);
void app_mypc110_pcic_reset(app_mypc110_pcic *pcic);
lib_status app_mypc110_pcic_install_routes(x86_core_base_machine_context *machine,
    app_mypc110_pcic *pcic);
/* The caller owns both medium leases and detaches them before destruction. */
lib_status app_mypc110_pcic_set_memory_card(app_mypc110_pcic *pcic, lib_u8 slot,
    lib_storage_medium *common, lib_storage_medium *attribute, lib_bool readonly);

#endif
