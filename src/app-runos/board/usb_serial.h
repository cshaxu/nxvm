#ifndef APP_RUNOS_BOARD_USB_SERIAL_H
#define APP_RUNOS_BOARD_USB_SERIAL_H

#include "ibmpc-hardware/chips/optical/optical_interface.h"

typedef struct app_runos_board_usb_serial {
    ibmpc_hardware_chips_optical_usb_function function;
    lib_u8 number, address, configuration, lines;
    lib_u8 coding[7], reply[67];
    lib_u8 length, offset, request, value;
    lib_bool notify;
} app_runos_board_usb_serial;

void app_runos_board_usb_serial_init(app_runos_board_usb_serial *serial, lib_u8 number);

#endif
