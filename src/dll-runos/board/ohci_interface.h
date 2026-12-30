#ifndef DLL_RUNOS_BOARD_OHCI_INTERFACE_H
#define DLL_RUNOS_BOARD_OHCI_INTERFACE_H

#include "optical_pci_interface.h"
#include "usb_serial.h"
#include "ports_interface.h"

typedef struct dll_runos_board_ohci {
    dll_runos_board_optical_pci endpoint;
    ibmpc_hardware_chips_optical_ohci *chip;
    dll_runos_storage_optical drives[IBMPC_HARDWARE_CHIPS_OPTICAL_USB_PORTS];
    dll_runos_board_usb_serial serial[DLL_RUNOS_BOARD_USB_SERIAL_PORTS];
    lib_u64 scan;
    dll_runos_storage_optical *fixed[2 + IBMPC_HARDWARE_CHIPS_OPTICAL_SCSI_TARGETS];
    lib_size fixed_count;
    lib_u32 letters;
} dll_runos_board_ohci;

lib_status dll_runos_board_ohci_install(dll_runos_board_pci_bus *bus, dll_runos_board_ohci *hc);
void dll_runos_board_ohci_reset(dll_runos_board_ohci *hc);
void dll_runos_board_ohci_close(dll_runos_board_ohci *hc);
lib_bool dll_runos_board_ohci_service(dll_runos_board_ohci *hc, lib_u64 ticks);

#endif
