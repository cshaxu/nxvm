#ifndef RUNOS_MMC_H
#define RUNOS_MMC_H

#include "atapi_interface.h"

/* Prepare a packet response in the channel buffer. On CHECK CONDITION
 * the selected drive owns the sense tuple until REQUEST SENSE. */
lib_bool runos_mmc_execute(runos_atapi *cd);

#endif
