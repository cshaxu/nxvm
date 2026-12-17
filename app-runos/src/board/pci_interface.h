#ifndef RUNOS_BOARD_PCI_H
#define RUNOS_BOARD_PCI_H

#include "x86-core-base/machine/machine_interface.h"

/* The session owns the address latch and clears it on machine reset. */
lib_status runos_pci_install(x86_core_machine *core, lib_u32 *address);

#endif
