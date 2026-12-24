#ifndef X86_OPTICAL_H
#define X86_OPTICAL_H

#include "nxvm-hardware/chips/optical/optical_interface.h"

typedef struct x86_disc {
    lib_u8 key, asc;
    lib_bool locked, unloaded;
} x86_disc;

typedef struct x86_mmc {
    lib_u8 cdb[12];
    lib_u32 length;
    lib_u8 data[1024u * 1024u];
} x86_mmc;

/* Prepare a packet response in the channel buffer. On CHECK CONDITION
 * the selected drive owns the sense tuple until REQUEST SENSE. */
lib_bool x86_mmc_execute(x86_mmc *cd, x86_disc *unit, const x86_optical *drive);


typedef struct x86_usb_disc {
    x86_optical drive;
    lib_u32 identity;
    x86_disc disc;
    x86_mmc command;
    lib_u32 offset;
    lib_u8 address, next_address;
    lib_u8 control[32];
    lib_u32 remaining;
    lib_u8 configuration;
    lib_u8 status[13];
    lib_bool sending, short_packet;
} x86_usb_disc;

/* Single LUN. Endpoint 0 control, 1 bulk IN and 2 bulk OUT. */
void x86_usb_disc_reset(x86_usb_disc *device);
int x86_usb_packet(x86_usb_disc *device, unsigned endpoint,
    unsigned direction, lib_u8 *data, lib_u32 bytes);

#endif
