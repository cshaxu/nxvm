#ifndef IBMPC_MACHINE_BACKEND_REQUEST_INTERFACE_H
#define IBMPC_MACHINE_BACKEND_REQUEST_INTERFACE_H

#include "lib/types/scalar_interface.h"
#include "lib/storage/medium_interface.h"

/* Immutable copied runtime request. The fixed App binding supplies machine
 * facts; this NXVM-family request contains only user-selectable values. */
#define IBMPC_MACHINE_BACKEND_REQUEST_PATH_MAX 1024u
#define IBMPC_MACHINE_BACKEND_REQUEST_MEDIA_SLOT_COUNT 2u

typedef struct ibmpc_machine_backend_request {
    lib_u8 file_name[IBMPC_MACHINE_BACKEND_REQUEST_PATH_MAX];
    lib_i32 console_control;
    lib_bool window;
    lib_bool full_screen;
    lib_u8 floppy[IBMPC_MACHINE_BACKEND_REQUEST_MEDIA_SLOT_COUNT][IBMPC_MACHINE_BACKEND_REQUEST_PATH_MAX];
    lib_u8 fixed_disk[IBMPC_MACHINE_BACKEND_REQUEST_MEDIA_SLOT_COUNT][IBMPC_MACHINE_BACKEND_REQUEST_PATH_MAX];
    lib_storage_medium_mode floppy_mode[IBMPC_MACHINE_BACKEND_REQUEST_MEDIA_SLOT_COUNT];
    lib_storage_medium_mode fixed_disk_mode[IBMPC_MACHINE_BACKEND_REQUEST_MEDIA_SLOT_COUNT];
    lib_size floppy_count;
    lib_size fixed_disk_count;
    lib_size memory_bytes;
} ibmpc_machine_backend_request;

#endif
