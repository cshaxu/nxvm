#ifndef IBMPC_HARDWARE_CHIPS_OPTICAL_OPTICAL_H
#define IBMPC_HARDWARE_CHIPS_OPTICAL_OPTICAL_H

#include "ibmpc-hardware/chips/optical/optical_interface.h"

typedef struct ibmpc_hardware_chips_optical_disc {
    lib_u8 key, asc;
    lib_bool locked, unloaded;
} ibmpc_hardware_chips_optical_disc;

typedef struct ibmpc_hardware_chips_optical_mmc {
    lib_u8 cdb[12];
    lib_u32 length;
    lib_u8 data[1024u * 1024u];
} ibmpc_hardware_chips_optical_mmc;

/* Prepare a packet response in the channel buffer. On CHECK CONDITION
 * the selected drive owns the sense tuple until REQUEST SENSE. */
lib_bool ibmpc_hardware_chips_optical_mmc_execute(ibmpc_hardware_chips_optical_mmc *cd, ibmpc_hardware_chips_optical_disc *unit, const ibmpc_hardware_chips_optical_device *drive);


typedef struct ibmpc_hardware_chips_optical_usb_disc {
    ibmpc_hardware_chips_optical_device drive;
    lib_u32 identity;
    ibmpc_hardware_chips_optical_disc disc;
    ibmpc_hardware_chips_optical_mmc command;
    lib_u32 offset;
    lib_u8 address, next_address;
    lib_u8 control[32];
    lib_u32 remaining;
    lib_u8 configuration;
    lib_u8 status[13];
    lib_bool sending, short_packet;
} ibmpc_hardware_chips_optical_usb_disc;

/* Single LUN. Endpoint 0 control, 1 bulk IN and 2 bulk OUT. */
void ibmpc_hardware_chips_optical_usb_disc_reset(ibmpc_hardware_chips_optical_usb_disc *device);
int ibmpc_hardware_chips_optical_usb_packet(ibmpc_hardware_chips_optical_usb_disc *device, unsigned endpoint,
    unsigned direction, lib_u8 *data, lib_u32 bytes);

#endif
