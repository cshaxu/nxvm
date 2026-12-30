/* Copyright 2012-2026 Neko. */
#ifndef IBMPC_HARDWARE_CHIPS_XTKEYBOARD_XTKEYBOARD_INTERFACE_H
#define IBMPC_HARDWARE_CHIPS_XTKEYBOARD_XTKEYBOARD_INTERFACE_H
#include "lib/types/scalar_interface.h"

typedef struct ibmpc_hardware_chips_xtkeyboard_device ibmpc_hardware_chips_xtkeyboard_device;
typedef struct ibmpc_hardware_chips_xtkeyboard_timing {
    lib_u64 reset_ticks;
    lib_u64 bat_ticks;
    lib_u64 first_edge_ticks;
    lib_u64 clock_ticks;
    /* Both zero disable typematic; otherwise both must be positive. */
    lib_u64 repeat_delay_ticks;
    lib_u64 repeat_period_ticks;
} ibmpc_hardware_chips_xtkeyboard_timing;

/* Qualified nine-bit XT serial model, not a keyboard MCU. Durations use the
 * caller's single service unit. All zero disables timed delivery; otherwise
 * all four durations must be positive. No host or board clock is owned here.
 * Optional typematic owns the last admitted one-byte set-1 make until its
 * break/reset. It shares the FIFO and serial deadline. Line inhibition,
 * full FIFO and refused completion freeze repeat time, without catch-up.
 * Multi-byte extensions are transported but not qualified 83-key repeats.
 * One execution owner. The borrowed receiver/context live until destroy and
 * must not reenter this object. OK accepts one byte; any failure accepts none.
 * Refused completion remains pending until receiver_ready or line release;
 * it has no clock deadline and never repeats completed serial edges. */
typedef lib_status (*ibmpc_hardware_chips_xtkeyboard_receive)(void *context, lib_u8 byte);
lib_status ibmpc_hardware_chips_xtkeyboard_create(const ibmpc_hardware_chips_xtkeyboard_timing *timing,
    ibmpc_hardware_chips_xtkeyboard_receive receive, void *context, ibmpc_hardware_chips_xtkeyboard_device **out_keyboard);
void ibmpc_hardware_chips_xtkeyboard_destroy(ibmpc_hardware_chips_xtkeyboard_device *keyboard);
void ibmpc_hardware_chips_xtkeyboard_reset(ibmpc_hardware_chips_xtkeyboard_device *keyboard);
void ibmpc_hardware_chips_xtkeyboard_set_lines(ibmpc_hardware_chips_xtkeyboard_device *keyboard,
    lib_bool clock_held, lib_bool clear_asserted);
void ibmpc_hardware_chips_xtkeyboard_receiver_ready(ibmpc_hardware_chips_xtkeyboard_device *keyboard);
lib_status ibmpc_hardware_chips_xtkeyboard_receive_native_bytes(ibmpc_hardware_chips_xtkeyboard_device *keyboard,
    const lib_u8 *bytes, lib_size count);
void ibmpc_hardware_chips_xtkeyboard_advance(ibmpc_hardware_chips_xtkeyboard_device *keyboard, lib_u64 ticks);
/* Observation only; UNSUPPORTED means no timed event, not a zero delay. */
lib_status ibmpc_hardware_chips_xtkeyboard_ticks_until_event(const ibmpc_hardware_chips_xtkeyboard_device *keyboard,
    lib_u64 *out_ticks);
#endif
