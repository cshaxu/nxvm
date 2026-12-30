#ifndef DLL_RUNOS_BOARD_ATAPI_INTERFACE_H
#define DLL_RUNOS_BOARD_ATAPI_INTERFACE_H

#include "../storage/optical_interface.h"
#include "pci_interface.h"

typedef struct dll_runos_board_atapi {
    dll_runos_storage_optical drives[2];
    lib_size units;
    ibmpc_hardware_board_base_pic_irq_source *irq;
    ibmpc_hardware_chips_optical_atapi *chip;
} dll_runos_board_atapi;

#endif
