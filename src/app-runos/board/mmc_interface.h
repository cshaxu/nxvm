#ifndef RUNOS_MMC_H
#define RUNOS_MMC_H

#include "../storage/optical_interface.h"

typedef struct runos_disc {
    lib_u8 key, asc;
    lib_bool locked, unloaded;
} runos_disc;

typedef struct runos_mmc {
    lib_u8 cdb[12];
    lib_u32 length;
    lib_u8 data[1024u * 1024u];
} runos_mmc;

/* Prepare a packet response in the channel buffer. On CHECK CONDITION
 * the selected drive owns the sense tuple until REQUEST SENSE. */
lib_bool runos_mmc_execute(runos_mmc *cd, runos_disc *unit, runos_optical *drive);

#endif
