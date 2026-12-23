#ifndef RUNOS_SCSI_INTERFACE_H
#define RUNOS_SCSI_INTERFACE_H

#include "pci_interface.h"
#include "mmc_interface.h"

/* Narrow optical bus. ID 7 belongs to the initiator. No disconnect or
 * tagged queuing: one command owns the bus until message acceptance. */
#define RUNOS_SCSI_TARGETS 7u

typedef struct runos_scsi {
    runos_optical drives[RUNOS_SCSI_TARGETS];
    lib_size units;
    runos_disc discs[RUNOS_SCSI_TARGETS];
    runos_mmc command;
    runos_pci_bus *bus;
    runos_pci_function pci;
    lib_u32 dma[8];
    lib_u32 offset, count;
    lib_u8 reg[16];
    lib_u8 fifo[16];
    lib_u8 used, target, phase, cause, step, result;
    lib_bool deferred;
} runos_scsi;

void runos_scsi_install(runos_scsi *scsi, runos_pci_bus *bus);
void runos_scsi_reset(runos_scsi *scsi);
lib_bool runos_scsi_service(runos_scsi *scsi);

#endif
