#ifndef RUNOS_OHCI_INTERFACE_H
#define RUNOS_OHCI_INTERFACE_H

#include "optical_pci_interface.h"

typedef struct runos_ohci {
    runos_optical_pci endpoint;
    nxvm_hardware_chips_optical_ohci *chip;
    runos_optical drives[NXVM_HARDWARE_CHIPS_OPTICAL_USB_PORTS];
    lib_u64 scan;
    runos_optical *fixed[2 + NXVM_HARDWARE_CHIPS_OPTICAL_SCSI_TARGETS];
    lib_size fixed_count;
    lib_u32 letters;
} runos_ohci;

lib_status runos_ohci_install(runos_pci_bus *bus, runos_ohci *hc);
void runos_ohci_reset(runos_ohci *hc);
void runos_ohci_close(runos_ohci *hc);
lib_bool runos_ohci_service(runos_ohci *hc, lib_u64 ticks);

#endif
