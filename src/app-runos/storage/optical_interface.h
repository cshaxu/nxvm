#ifndef RUNOS_OPTICAL_INTERFACE_H
#define RUNOS_OPTICAL_INTERFACE_H

#include "lib/types/scalar_interface.h"

#define RUNOS_CD_SECTOR 2048u

/* Startup discovery fixes drive identity. A guest may unload a disc
 * locally but never opens the host tray or writes to the device. */
typedef struct runos_optical {
    void *handle;
    lib_u32 sectors;
    lib_u32 generation;
    char letter;
} runos_optical;

lib_size runos_optical_discover(runos_optical *drives, lib_size capacity);
void runos_optical_close(runos_optical *drive);
void runos_optical_refresh(runos_optical *drive);
lib_bool runos_optical_read(runos_optical *drive, lib_u32 lba, lib_u32 count, lib_u8 *bytes);

#endif
