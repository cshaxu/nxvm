#ifndef DLL_RUNOS_BOARD_OPTICAL_PCI_INTERFACE_H
#define DLL_RUNOS_BOARD_OPTICAL_PCI_INTERFACE_H

#include "pci_interface.h"
#include "../storage/optical_interface.h"

typedef struct dll_runos_board_optical_pci {
    dll_runos_board_pci_bus *bus;
    dll_runos_board_pci_function pci;
    dll_runos_storage_optical *single_target;
} dll_runos_board_optical_pci;

typedef struct dll_runos_board_scsi {
    dll_runos_board_optical_pci endpoint;
    lib_bool lsi;
    ibmpc_hardware_chips_optical_mpt *mpt;
    ibmpc_hardware_chips_optical_scsi *chip;
    dll_runos_storage_optical drives[IBMPC_HARDWARE_CHIPS_OPTICAL_SCSI_TARGETS];
    lib_size units;
} dll_runos_board_scsi;

ibmpc_hardware_chips_optical_bus dll_runos_board_optical_bus_bind(dll_runos_board_optical_pci *endpoint, dll_runos_board_pci_bus *bus);
lib_bool dll_runos_board_scsi_service(dll_runos_board_scsi *s);
void dll_runos_board_scsi_reset(dll_runos_board_scsi *s);
lib_status dll_runos_board_scsi_install(dll_runos_board_scsi *s, dll_runos_board_pci_bus *bus);

#endif
