#ifndef NXVM_HARDWARE_BOARD_BASE_DEVICE_FLOPPY_H
#define NXVM_HARDWARE_BOARD_BASE_DEVICE_FLOPPY_H
#include "lib/types/scalar_interface.h"

#include "nxvm-hardware/board-base/media_interface.h"
#include "nxvm-hardware/board-base/fdc_config_interface.h"

typedef enum nxvm_hardware_board_base_floppy_kind {
    NXVM_HARDWARE_BOARD_BASE_FLOPPY_35_1440K = 0,
    NXVM_HARDWARE_BOARD_BASE_FLOPPY_525_1200K,
    NXVM_HARDWARE_BOARD_BASE_FLOPPY_525_360K,
    NXVM_HARDWARE_BOARD_BASE_FLOPPY_35_720K
} nxvm_hardware_board_base_floppy_kind;

const nxvm_hardware_board_base_media_geometry *nxvm_hardware_board_base_floppy_geometry_get(
    nxvm_hardware_board_base_floppy_kind kind);
lib_u8 nxvm_hardware_board_base_floppy_cmos_type_get(nxvm_hardware_board_base_floppy_kind kind);
nxvm_hardware_board_base_fdc_channel_provider nxvm_hardware_board_base_floppy_channel_get(
    nxvm_hardware_board_base_floppy_kind kind);

#endif
