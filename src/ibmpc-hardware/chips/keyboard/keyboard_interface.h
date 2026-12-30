/* Copyright 2012-2026 Neko. */
#ifndef IBMPC_HARDWARE_CHIPS_KEYBOARD_KEYBOARD_INTERFACE_H
#define IBMPC_HARDWARE_CHIPS_KEYBOARD_KEYBOARD_INTERFACE_H
#include "lib/types/scalar_interface.h"

typedef struct ibmpc_hardware_chips_keyboard_device ibmpc_hardware_chips_keyboard_device;

typedef struct ibmpc_hardware_chips_keyboard_signals {
    lib_u8 scan_set;
    lib_u8 leds;
    lib_bool scanning;
    lib_bool bat_ready;
    lib_u8 repeat_bytes;
    lib_u32 repeat_ticks;
} ibmpc_hardware_chips_keyboard_signals;

/* Scoped connection, not retained. A reply is copied before return. A stream
 * reset discards unsent native bytes and partial encoding, never controller
 * output already accepted or command replies.
 * Delivery may record accepted output and take pending BAT; it may not issue
 * another command, reset, advance or destroy this keyboard recursively. */
typedef struct ibmpc_hardware_chips_keyboard_link {
    void (*reply)(void *context, const lib_u8 *bytes, lib_u8 count);
    void (*stream_reset)(void *context);
    void *context;
} ibmpc_hardware_chips_keyboard_link;

/* Qualified existing AT keyboard model. One execution owner; no host, IRQ,
 * controller, output FIFO or board-clock ownership. */
lib_status ibmpc_hardware_chips_keyboard_create(ibmpc_hardware_chips_keyboard_device **out_keyboard);
void ibmpc_hardware_chips_keyboard_destroy(ibmpc_hardware_chips_keyboard_device *keyboard);
void ibmpc_hardware_chips_keyboard_reset(ibmpc_hardware_chips_keyboard_device *keyboard);
void ibmpc_hardware_chips_keyboard_write(ibmpc_hardware_chips_keyboard_device *keyboard, lib_u8 value,
    const ibmpc_hardware_chips_keyboard_link *link);
/* Abort only the incomplete command/parameter transaction. */
void ibmpc_hardware_chips_keyboard_cancel_parameter(ibmpc_hardware_chips_keyboard_device *keyboard);
ibmpc_hardware_chips_keyboard_signals ibmpc_hardware_chips_keyboard_get_signals(const ibmpc_hardware_chips_keyboard_device *keyboard);

/* First interface release produces one startup BAT unless explicit reset
 * already owns it. Transport takes BAT only when it can admit that byte. */
lib_bool ibmpc_hardware_chips_keyboard_start(ibmpc_hardware_chips_keyboard_device *keyboard);
lib_bool ibmpc_hardware_chips_keyboard_take_bat(ibmpc_hardware_chips_keyboard_device *keyboard);
void ibmpc_hardware_chips_keyboard_clear_bat(ibmpc_hardware_chips_keyboard_device *keyboard);
/* Record the transport-accepted replay byte; controller-origin bytes never
 * enter this history. Preserves the existing qualified resend observation. */
void ibmpc_hardware_chips_keyboard_note_output(ibmpc_hardware_chips_keyboard_device *keyboard, lib_u8 byte);

/* Admit a bounded native stream and prepare bytes for the caller's transport.
 * The caller queues output only on OK. Failure leaves endpoint state intact
 * and output_count zero; output storage itself may have been written. Partial
 * wire prefixes may span calls, but one submitted array is failure-atomic. */
lib_status ibmpc_hardware_chips_keyboard_admit(ibmpc_hardware_chips_keyboard_device *keyboard, const lib_u8 *bytes,
    lib_size count, lib_u8 *output, lib_size capacity, lib_size *output_count);
void ibmpc_hardware_chips_keyboard_set_typematic_timing(ibmpc_hardware_chips_keyboard_device *keyboard,
    lib_u32 initial_ticks, lib_u32 repeat_ticks);
/* Units are caller-configured service ticks. The scoped sink receives repeat
 * sequences through the same bounded transport as ordinary input; no byte
 * backlog is kept here. True means at least one sequence was accepted. Failed
 * delivery retains one due repeat, not a backlog of elapsed repeats. */
lib_bool ibmpc_hardware_chips_keyboard_advance(ibmpc_hardware_chips_keyboard_device *keyboard, lib_u64 elapsed_ticks,
    lib_status (*repeat)(void *context, const lib_u8 *bytes, lib_size count),
    void *context);

/* Stateless scan-code vocabulary shared by keyboard repeat classification
 * and an independently composed controller's optional translation. */
lib_u8 ibmpc_hardware_chips_keyboard_set2_to_set1(lib_u8 byte, lib_bool *out_known);
#endif
