#include "lib/types/scalar_interface.h"
/* Copyright 2012-2014 Neko. */

#ifndef IBMPC_HARDWARE_BOARD_BASE_PC_AT_ROM_INTERFACE_H
#define IBMPC_HARDWARE_BOARD_BASE_PC_AT_ROM_INTERFACE_H

#include "x86-core-base/machine/firmware_interface.h"
#include "ibmpc-hardware/board-base/rom_validation_interface.h"

#define IBMPC_HARDWARE_BOARD_BASE_EXTERNAL_PC_AT_ROM_BYTES (64u * 1024u)
#define IBMPC_HARDWARE_BOARD_BASE_EXTERNAL_PC_AT_ROM_CHIP_BYTES (32u * 1024u)
#define IBMPC_HARDWARE_BOARD_BASE_EXTERNAL_PC_AT_VIDEO_ROM_MAX_BYTES IBMPC_HARDWARE_BOARD_BASE_BYOB_OPTION_ROM_MAX_BYTES

typedef struct ibmpc_hardware_board_base_external_pc_at_rom_context {
    const lib_u8 *image;
    const lib_u8 *video;
    lib_size video_bytes;
} ibmpc_hardware_board_base_external_pc_at_rom_context;

const x86_core_base_machine_firmware_provider *ibmpc_hardware_board_base_external_pc_at_rom_provider(void);

#endif
