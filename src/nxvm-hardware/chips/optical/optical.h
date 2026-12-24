#ifndef NXVM_HARDWARE_CHIPS_OPTICAL_OPTICAL_H
#define NXVM_HARDWARE_CHIPS_OPTICAL_OPTICAL_H

#include "nxvm-hardware/chips/optical/optical_interface.h"

typedef struct nxvm_hardware_chips_optical_disc {
    lib_u8 key, asc;
    lib_bool locked, unloaded;
} nxvm_hardware_chips_optical_disc;

typedef struct nxvm_hardware_chips_optical_mmc {
    lib_u8 cdb[12];
    lib_u32 length;
    lib_u8 data[1024u * 1024u];
} nxvm_hardware_chips_optical_mmc;

/* Prepare a packet response in the channel buffer. On CHECK CONDITION
 * the selected drive owns the sense tuple until REQUEST SENSE. */
lib_bool nxvm_hardware_chips_optical_mmc_execute(nxvm_hardware_chips_optical_mmc *cd, nxvm_hardware_chips_optical_disc *unit, const nxvm_hardware_chips_optical_device *drive);


typedef struct nxvm_hardware_chips_optical_usb_disc {
    nxvm_hardware_chips_optical_device drive;
    lib_u32 identity;
    nxvm_hardware_chips_optical_disc disc;
    nxvm_hardware_chips_optical_mmc command;
    lib_u32 offset;
    lib_u8 address, next_address;
    lib_u8 control[32];
    lib_u32 remaining;
    lib_u8 configuration;
    lib_u8 status[13];
    lib_bool sending, short_packet;
} nxvm_hardware_chips_optical_usb_disc;

/* Single LUN. Endpoint 0 control, 1 bulk IN and 2 bulk OUT. */
void nxvm_hardware_chips_optical_usb_disc_reset(nxvm_hardware_chips_optical_usb_disc *device);
int nxvm_hardware_chips_optical_usb_packet(nxvm_hardware_chips_optical_usb_disc *device, unsigned endpoint,
    unsigned direction, lib_u8 *data, lib_u32 bytes);

#endif
