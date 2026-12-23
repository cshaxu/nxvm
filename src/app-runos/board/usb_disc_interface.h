#ifndef RUNOS_USB_DISC_INTERFACE_H
#define RUNOS_USB_DISC_INTERFACE_H

#include "mmc_interface.h"

typedef struct runos_usb_disc {
    runos_optical drive;
    runos_disc disc;
    runos_mmc command;
    lib_u32 offset;
    lib_u8 address, next_address;
    lib_u8 control[32];
    lib_u32 remaining;
    lib_u8 configuration;
    lib_u8 status[13];
    lib_bool sending, short_packet;
} runos_usb_disc;

/* Single LUN. Endpoint 0 control, 1 bulk IN and 2 bulk OUT. */
void runos_usb_disc_reset(runos_usb_disc *device);
int runos_usb_packet(runos_usb_disc *device, unsigned endpoint,
    unsigned direction, lib_u8 *data, lib_u32 bytes);

#endif
