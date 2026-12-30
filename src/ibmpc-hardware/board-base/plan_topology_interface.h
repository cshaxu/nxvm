#ifndef IBMPC_HARDWARE_BOARD_BASE_PLAN_TOPOLOGY_INTERFACE_H
#define IBMPC_HARDWARE_BOARD_BASE_PLAN_TOPOLOGY_INTERFACE_H
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "ibmpc-hardware/board-base/fdc_config_interface.h"
#include "ibmpc-hardware/board-base/hdc_config_interface.h"

/* Every optional topology is copied into the Board-owned plan before machine
 * creation. Runtime endpoints are registered separately and never enter this
 * public declaration. */
struct ibmpc_hardware_board_base_plan_topology {
    lib_u8 absent_memory_count;
    ibmpc_hardware_board_base_absent_memory_config absent_memory[IBMPC_HARDWARE_BOARD_BASE_ABSENT_MEMORY_WINDOW_COUNT];
    lib_u8 memory_alias_count;
    x86_core_base_machine_memory_alias_config memory_alias[IBMPC_HARDWARE_BOARD_BASE_MEMORY_ALIAS_COUNT];
    lib_u8 planar_parity_present;
    ibmpc_hardware_board_at_planar_parity_config planar_parity;
    lib_u8 display_present;
    ibmpc_hardware_board_base_display_config display;
    lib_u8 dma_present;
    ibmpc_hardware_board_base_dma_wiring dma;
    lib_u8 rtc_cmos_present;
    ibmpc_hardware_board_base_rtc_cmos_config rtc_cmos;
    lib_u8 fdc_present;
    ibmpc_hardware_board_base_fdc_drive_bindings fdc_drives;
    ibmpc_hardware_board_base_fdc_config fdc;
    lib_u8 hdc_present;
    ibmpc_hardware_board_base_media_id hdc_media_id;
    ibmpc_hardware_board_base_media_id hdc_slave_media_id;
    ibmpc_hardware_board_base_hdc_config hdc;
};

#endif
