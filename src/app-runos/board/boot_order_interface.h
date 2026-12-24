#ifndef RUNOS_BOOT_ORDER_INTERFACE_H
#define RUNOS_BOOT_ORDER_INTERFACE_H

#include "lib/types/scalar_interface.h"

typedef enum runos_boot_class {
    RUNOS_BOOT_USB, RUNOS_BOOT_CDROM, RUNOS_BOOT_FDD, RUNOS_BOOT_HDD, RUNOS_BOOT_CLASSES
} runos_boot_class;

typedef struct runos_boot_order {
    runos_boot_class sequence[RUNOS_BOOT_CLASSES];
} runos_boot_order;

typedef struct runos_boot_targets {
    runos_boot_order order;
    lib_size atapi, scsi;
    lib_bool ohci, disk;
} runos_boot_targets;

#endif
