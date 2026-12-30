/* Copyright 2012-2026 Neko. */
#ifndef IBMPC_HARDWARE_CHIPS_PIC8259_PIC8259_INTERFACE_H
#define IBMPC_HARDWARE_CHIPS_PIC8259_PIC8259_INTERFACE_H
#include "lib/types/scalar_interface.h"

typedef struct ibmpc_hardware_chips_pic8259_device ibmpc_hardware_chips_pic8259_device;
typedef struct ibmpc_hardware_chips_pic8259_request {
    lib_u8 line;
    lib_u8 vector;
    lib_bool cascade;
} ibmpc_hardware_chips_pic8259_request;

typedef struct ibmpc_hardware_chips_pic8259_register_state {
    lib_u8 irr;
    lib_u8 imr;
    lib_u8 isr;
} ibmpc_hardware_chips_pic8259_register_state;

/* Copied diagnostics, without changing OCW3, polling or acknowledgement. */
lib_status ibmpc_hardware_chips_pic8259_capture_registers(const ibmpc_hardware_chips_pic8259_device *pic,
    ibmpc_hardware_chips_pic8259_register_state *out_state);

/* One execution owner. Each instance models one controller, never a pair.
 * Board source aggregation, port decode and cascade wiring are external.
 * No operation calls or owns another chip. Stop callers before destruction. */
/* cascade_master is the construction-fixed SP/board role; it does not supply
 * a peer pointer or override the guest's ICW cascade programming. */
lib_status ibmpc_hardware_chips_pic8259_create(lib_bool cascade_master, ibmpc_hardware_chips_pic8259_device **out_pic);
void ibmpc_hardware_chips_pic8259_destroy(ibmpc_hardware_chips_pic8259_device *pic);
void ibmpc_hardware_chips_pic8259_reset(ibmpc_hardware_chips_pic8259_device *pic);
/* Selector 0 is command, 1 is data. Reads preserve *io_value when the chip
 * does not drive the bus. A poll read acknowledges; it is not an observation. */
void ibmpc_hardware_chips_pic8259_read_register(ibmpc_hardware_chips_pic8259_device *pic, lib_u8 selector, lib_u8 *io_value);
void ibmpc_hardware_chips_pic8259_write_register(ibmpc_hardware_chips_pic8259_device *pic, lib_u8 selector, lib_u8 value);
/* Resolved IRQ levels, newly asserted requests, and available slave INT lines.
 * The board supplies edge events once; level refresh may repeat. Cascade
 * inputs are accepted only at lines enabled by this controller's ICW3. */
void ibmpc_hardware_chips_pic8259_set_inputs(ibmpc_hardware_chips_pic8259_device *pic, lib_u8 levels, lib_u8 asserted_requests,
    lib_u8 cascade_lines);
/* The programmed CAS identity is available only in cascade mode. */
lib_bool ibmpc_hardware_chips_pic8259_cascade_address(const ibmpc_hardware_chips_pic8259_device *pic, lib_u8 *out_address);
/* Observation returns INVALID_STATE without changing output when no request
 * is eligible. Acknowledge selects and consumes one request; with no eligible
 * request it returns the existing spurious vector (zero before initialization).
 * Cascade routing and the slave's subsequent acknowledge belong to the board. */
lib_status ibmpc_hardware_chips_pic8259_select(const ibmpc_hardware_chips_pic8259_device *pic, ibmpc_hardware_chips_pic8259_request *out_request);
ibmpc_hardware_chips_pic8259_request ibmpc_hardware_chips_pic8259_acknowledge(ibmpc_hardware_chips_pic8259_device *pic);
/* Copied per-line durations in caller-defined guest units; no host time.
 * Reset preserves durations. No-event and bad arguments are distinct. */
void ibmpc_hardware_chips_pic8259_set_irq_timing(ibmpc_hardware_chips_pic8259_device *pic, const lib_u32 ticks[8]);
/* True when a nonzero unmask countdown reached zero in this advance. */
lib_bool ibmpc_hardware_chips_pic8259_advance(ibmpc_hardware_chips_pic8259_device *pic, lib_u64 elapsed_ticks);
lib_status ibmpc_hardware_chips_pic8259_ticks_until_event(const ibmpc_hardware_chips_pic8259_device *pic, lib_u64 *out_ticks);
#endif
