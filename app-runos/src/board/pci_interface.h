#ifndef RUNOS_BOARD_PCI_H
#define RUNOS_BOARD_PCI_H

#include "x86-core-base/machine/machine_interface.h"

/* Configuration state belongs to the executor, including across CF9. */
typedef struct runos_pci_bus {
    lib_u32 address;
    lib_u8 cache_line[3];
    lib_u8 ide_line;
} runos_pci_bus;

void runos_pci_reset(runos_pci_bus *bus);
lib_status runos_pci_install(x86_core_machine *core, runos_pci_bus *bus);

#endif
