#ifndef IBMPC_HARDWARE_BOARD_BASE_DEVICE_FLOPPY_H
#define IBMPC_HARDWARE_BOARD_BASE_DEVICE_FLOPPY_H
#include "lib/types/scalar_interface.h"

#include "ibmpc-hardware/board-base/media_interface.h"
#include "ibmpc-hardware/board-base/fdc_config_interface.h"

typedef enum ibmpc_hardware_board_base_floppy_kind {
    IBMPC_HARDWARE_BOARD_BASE_FLOPPY_35_1440K = 0,
    IBMPC_HARDWARE_BOARD_BASE_FLOPPY_525_1200K,
    IBMPC_HARDWARE_BOARD_BASE_FLOPPY_525_360K,
    IBMPC_HARDWARE_BOARD_BASE_FLOPPY_35_720K
} ibmpc_hardware_board_base_floppy_kind;

const ibmpc_hardware_board_base_media_geometry *ibmpc_hardware_board_base_floppy_geometry_get(
    ibmpc_hardware_board_base_floppy_kind kind);
lib_u8 ibmpc_hardware_board_base_floppy_cmos_type_get(ibmpc_hardware_board_base_floppy_kind kind);
ibmpc_hardware_board_base_fdc_channel_provider ibmpc_hardware_board_base_floppy_channel_get(
    ibmpc_hardware_board_base_floppy_kind kind);

#endif
