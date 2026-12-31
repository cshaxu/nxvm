#ifndef APP_RUNOS_BOARD_OPTICAL_PCI_INTERFACE_H
#define APP_RUNOS_BOARD_OPTICAL_PCI_INTERFACE_H

#include "pci_interface.h"
#include "../storage/optical_interface.h"

typedef struct app_runos_board_optical_pci {
    app_runos_board_pci_bus *bus;
    app_runos_board_pci_function pci;
    app_runos_storage_optical *single_target;
} app_runos_board_optical_pci;

typedef struct app_runos_board_scsi {
    app_runos_board_optical_pci endpoint;
    lib_bool lsi;
    ibmpc_hardware_chips_optical_mpt *mpt;
    ibmpc_hardware_chips_optical_scsi *chip;
    app_runos_storage_optical drives[IBMPC_HARDWARE_CHIPS_OPTICAL_SCSI_TARGETS];
    lib_size units;
} app_runos_board_scsi;

ibmpc_hardware_chips_optical_bus app_runos_board_optical_bus_bind(app_runos_board_optical_pci *endpoint, app_runos_board_pci_bus *bus);
lib_bool app_runos_board_scsi_service(app_runos_board_scsi *s);
void app_runos_board_scsi_reset(app_runos_board_scsi *s);
lib_status app_runos_board_scsi_install(app_runos_board_scsi *s, app_runos_board_pci_bus *bus);

#endif
