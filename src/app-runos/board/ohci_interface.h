#ifndef APP_RUNOS_BOARD_OHCI_INTERFACE_H
#define APP_RUNOS_BOARD_OHCI_INTERFACE_H

#include "optical_pci_interface.h"
#include "usb_serial.h"
#include "ports_interface.h"

typedef struct app_runos_board_ohci {
    app_runos_board_optical_pci endpoint;
    ibmpc_hardware_chips_optical_ohci *chip;
    app_runos_storage_optical drives[IBMPC_HARDWARE_CHIPS_OPTICAL_USB_PORTS];
    app_runos_board_usb_serial serial[APP_RUNOS_BOARD_USB_SERIAL_PORTS];
    lib_u64 scan;
    app_runos_storage_optical *fixed[2 + IBMPC_HARDWARE_CHIPS_OPTICAL_SCSI_TARGETS];
    lib_size fixed_count;
    lib_u32 letters;
} app_runos_board_ohci;

lib_status app_runos_board_ohci_install(app_runos_board_pci_bus *bus, app_runos_board_ohci *hc);
void app_runos_board_ohci_reset(app_runos_board_ohci *hc);
void app_runos_board_ohci_close(app_runos_board_ohci *hc);
lib_bool app_runos_board_ohci_service(app_runos_board_ohci *hc, lib_u64 ticks);

#endif
