#ifndef NXVM_BOARD_PLAN_TOPOLOGY_INTERFACE_H
#define NXVM_BOARD_PLAN_TOPOLOGY_INTERFACE_H
#include "nxvm-hardware/board-base/machine_board_interface.h"
#include "nxvm-hardware/board-base/fdc_config_interface.h"
#include "nxvm-hardware/board-base/hdc_config_interface.h"

/* Every optional topology is copied into the Board-owned plan before machine
 * creation. Runtime endpoints are registered separately and never enter this
 * public declaration. */
struct nxvm_board_plan_topology {
    lib_u8 absent_memory_count;
    nxvm_board_absent_memory_config absent_memory[NXVM_BOARD_ABSENT_MEMORY_WINDOW_COUNT];
    lib_u8 memory_alias_count;
    x86_core_machine_memory_alias_config memory_alias[NXVM_BOARD_MEMORY_ALIAS_COUNT];
    lib_u8 planar_parity_present;
    nxvm_board_planar_parity_config planar_parity;
    lib_u8 display_present;
    nxvm_board_display_config display;
    lib_u8 dma_present;
    nxvm_board_dma_wiring dma;
    lib_u8 rtc_cmos_present;
    nxvm_board_rtc_cmos_config rtc_cmos;
    lib_u8 fdc_present;
    nxvm_board_fdc_drive_bindings fdc_drives;
    nxvm_board_fdc_config fdc;
    lib_u8 hdc_present;
    nxvm_board_media_id hdc_media_id;
    nxvm_board_media_id hdc_slave_media_id;
    nxvm_board_hdc_config hdc;
};

#endif
