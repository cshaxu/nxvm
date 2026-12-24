/* Copyright 2012-2026 Neko. */
#ifndef NXVM_HARDWARE_CHIPS_PS2MOUSE_PS2MOUSE_INTERFACE_H
#define NXVM_HARDWARE_CHIPS_PS2MOUSE_PS2MOUSE_INTERFACE_H
#include "lib/types/scalar_interface.h"

typedef struct nxvm_hardware_chips_ps2mouse_device nxvm_hardware_chips_ps2mouse_device;

typedef struct nxvm_hardware_chips_ps2mouse_reply {
    lib_u8 bytes[4];
    lib_u8 count;
} nxvm_hardware_chips_ps2mouse_reply;

/* Existing three-byte AUX-device model, not a complete PS/2 implementation.
 * One execution owner; no controller, host input, clock or IRQ ownership.
 * Commands produce copied replies for the caller's serial transport. */
lib_status nxvm_hardware_chips_ps2mouse_create(nxvm_hardware_chips_ps2mouse_device **out_mouse);
void nxvm_hardware_chips_ps2mouse_destroy(nxvm_hardware_chips_ps2mouse_device *mouse);
void nxvm_hardware_chips_ps2mouse_reset(nxvm_hardware_chips_ps2mouse_device *mouse);
lib_status nxvm_hardware_chips_ps2mouse_write(nxvm_hardware_chips_ps2mouse_device *mouse, lib_u8 value,
    nxvm_hardware_chips_ps2mouse_reply *out_reply);

/* The scoped receiver accepts all three copied bytes or none. It must not
 * reenter or destroy this device. A failed delivery leaves button state
 * unchanged; unchanged zero-motion input needs no delivery. No callback or
 * packet pointer is retained. Transport readiness belongs to the caller. */
typedef lib_status (*nxvm_hardware_chips_ps2mouse_receive)(void *context,
    const lib_u8 packet[3]);
lib_status nxvm_hardware_chips_ps2mouse_report(nxvm_hardware_chips_ps2mouse_device *mouse,
    lib_i16 delta_x, lib_i16 delta_y, lib_u8 buttons,
    nxvm_hardware_chips_ps2mouse_receive receive, void *context);
#endif
