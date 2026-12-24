#ifndef RUNOS_ATAPI_INTERFACE_H
#define RUNOS_ATAPI_INTERFACE_H

#include "../storage/optical_interface.h"
#include "pci_interface.h"

typedef struct runos_atapi {
    runos_optical drives[2];
    lib_size units;
    nxvm_hardware_board_base_pic_irq_source *irq;
    nxvm_hardware_chips_optical_atapi *chip;
} runos_atapi;

#endif
