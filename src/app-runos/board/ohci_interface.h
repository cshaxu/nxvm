#ifndef RUNOS_OHCI_INTERFACE_H
#define RUNOS_OHCI_INTERFACE_H

#include "pci_interface.h"
#include "usb_disc_interface.h"

#define RUNOS_USB_PORTS 8u
typedef struct runos_ohci {
    runos_pci_function pci;
    runos_pci_bus *bus;
    lib_u32 reg[21 + RUNOS_USB_PORTS];
    runos_usb_disc ports[RUNOS_USB_PORTS];
    lib_u64 frame, scan;
    const runos_optical *fixed[9];
    lib_size fixed_count;
    lib_u32 letters, reserved;
    lib_u8 buffer[8192];
} runos_ohci;

lib_status runos_ohci_install(runos_pci_bus *bus, runos_ohci *hc);
void runos_ohci_reset(runos_ohci *hc);
void runos_ohci_close(runos_ohci *hc);
lib_bool runos_ohci_service(runos_ohci *hc, lib_u64 ticks);

#endif
