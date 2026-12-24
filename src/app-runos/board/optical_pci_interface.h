#ifndef RUNOS_OPTICAL_PCI_INTERFACE_H
#define RUNOS_OPTICAL_PCI_INTERFACE_H

#include "pci_interface.h"
#include "../storage/optical_interface.h"

typedef struct runos_optical_pci {
    runos_pci_bus *bus;
    runos_pci_function pci;
    runos_optical *single_target;
} runos_optical_pci;

typedef struct runos_scsi {
    runos_optical_pci endpoint;
    lib_bool lsi;
    nxvm_hardware_chips_optical_mpt *mpt;
    nxvm_hardware_chips_optical_scsi *chip;
    runos_optical drives[NXVM_HARDWARE_CHIPS_OPTICAL_SCSI_TARGETS];
    lib_size units;
} runos_scsi;

nxvm_hardware_chips_optical_bus runos_optical_bus_bind(runos_optical_pci *endpoint, runos_pci_bus *bus);
lib_bool runos_scsi_service(runos_scsi *s);
void runos_scsi_reset(runos_scsi *s);
lib_status runos_scsi_install(runos_scsi *s, runos_pci_bus *bus);

#endif
