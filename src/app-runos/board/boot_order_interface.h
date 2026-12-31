#ifndef APP_RUNOS_BOARD_BOOT_ORDER_INTERFACE_H
#define APP_RUNOS_BOARD_BOOT_ORDER_INTERFACE_H

#include "lib/types/scalar_interface.h"

typedef enum app_runos_board_boot_class {
    APP_RUNOS_BOARD_BOOT_USB, APP_RUNOS_BOARD_BOOT_CDROM, APP_RUNOS_BOARD_BOOT_FDD, APP_RUNOS_BOARD_BOOT_HDD, APP_RUNOS_BOARD_BOOT_CLASSES
} app_runos_board_boot_class;

typedef struct app_runos_board_boot_order {
    app_runos_board_boot_class sequence[APP_RUNOS_BOARD_BOOT_CLASSES];
} app_runos_board_boot_order;

typedef struct app_runos_board_boot_targets {
    app_runos_board_boot_order order;
    lib_size atapi, scsi;
    lib_bool ohci, disk;
} app_runos_board_boot_targets;

#endif
