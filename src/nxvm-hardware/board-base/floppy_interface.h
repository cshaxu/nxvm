#ifndef NXVM_BOARD_DEVICE_FLOPPY_H
#define NXVM_BOARD_DEVICE_FLOPPY_H
#include "lib/types/scalar_interface.h"

#include "nxvm-hardware/board-base/media_interface.h"
#include "nxvm-hardware/board-base/fdc_config_interface.h"

typedef enum nxvm_board_floppy_kind {
    NXVM_BOARD_FLOPPY_35_1440K = 0,
    NXVM_BOARD_FLOPPY_525_1200K,
    NXVM_BOARD_FLOPPY_525_360K,
    NXVM_BOARD_FLOPPY_35_720K
} nxvm_board_floppy_kind;

const nxvm_board_media_geometry *nxvm_board_floppy_geometry_get(
    nxvm_board_floppy_kind kind);
lib_u8 nxvm_board_floppy_cmos_type_get(nxvm_board_floppy_kind kind);
nxvm_board_fdc_channel_provider nxvm_board_floppy_channel_get(
    nxvm_board_floppy_kind kind);

#endif
