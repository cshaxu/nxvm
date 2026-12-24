#ifndef RUNOS_ATAPI_INTERFACE_H
#define RUNOS_ATAPI_INTERFACE_H

#include "../storage/optical_interface.h"
#include "pci_interface.h"

typedef struct runos_atapi {
    runos_optical drives[2];
    lib_size units;
    x86_nxvm_board_pic_irq_source *irq;
    x86_atapi *chip;
} runos_atapi;

#endif
