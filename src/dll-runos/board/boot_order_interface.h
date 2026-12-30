#ifndef DLL_RUNOS_BOARD_BOOT_ORDER_INTERFACE_H
#define DLL_RUNOS_BOARD_BOOT_ORDER_INTERFACE_H

#include "lib/types/scalar_interface.h"

typedef enum dll_runos_board_boot_class {
    DLL_RUNOS_BOARD_BOOT_USB, DLL_RUNOS_BOARD_BOOT_CDROM, DLL_RUNOS_BOARD_BOOT_FDD, DLL_RUNOS_BOARD_BOOT_HDD, DLL_RUNOS_BOARD_BOOT_CLASSES
} dll_runos_board_boot_class;

typedef struct dll_runos_board_boot_order {
    dll_runos_board_boot_class sequence[DLL_RUNOS_BOARD_BOOT_CLASSES];
} dll_runos_board_boot_order;

typedef struct dll_runos_board_boot_targets {
    dll_runos_board_boot_order order;
    lib_size atapi, scsi;
    lib_bool ohci, disk;
} dll_runos_board_boot_targets;

#endif
