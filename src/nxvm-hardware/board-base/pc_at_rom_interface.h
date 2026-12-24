#include "lib/types/scalar_interface.h"
/* Copyright 2012-2014 Neko. */

#ifndef NXVM_BOARD_PC_AT_ROM_INTERFACE_H
#define NXVM_BOARD_PC_AT_ROM_INTERFACE_H

#include "x86-core-base/machine/firmware_interface.h"
#include "nxvm-hardware/board-base/rom_validation_interface.h"

#define NXVM_BOARD_EXTERNAL_PC_AT_ROM_BYTES (64u * 1024u)
#define NXVM_BOARD_EXTERNAL_PC_AT_ROM_CHIP_BYTES (32u * 1024u)
#define NXVM_BOARD_EXTERNAL_PC_AT_VIDEO_ROM_MAX_BYTES NXVM_BOARD_BYOB_OPTION_ROM_MAX_BYTES

typedef struct nxvm_board_external_pc_at_rom_context {
    const lib_u8 *image;
    const lib_u8 *video;
    lib_size video_bytes;
} nxvm_board_external_pc_at_rom_context;

const x86_core_machine_firmware_provider *nxvm_board_external_pc_at_rom_provider(void);

#endif
