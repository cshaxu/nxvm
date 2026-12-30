/* Copyright 2012-2026 Neko. */
#ifndef IBMPC_HARDWARE_BOARD_AT_KBC_INTERFACE_H
#define IBMPC_HARDWARE_BOARD_AT_KBC_INTERFACE_H

#include "lib/types/scalar_interface.h"
#include "x86-core-base/machine/port_interface.h"
#include "ibmpc-hardware/chips/kbc8042/kbc8042_interface.h"

typedef struct ibmpc_hardware_board_at_kbc ibmpc_hardware_board_at_kbc;
typedef void (*ibmpc_hardware_board_at_kbc_irq_line)(void *context,
    lib_bool auxiliary, lib_bool asserted);
typedef ibmpc_hardware_chips_kbc8042_command_extension_result (*ibmpc_hardware_board_at_kbc_command_extension)(
    void *context, lib_u8 command, lib_u8 input_port, lib_u8 command_byte,
    lib_u8 *out_data);

/* Serialized PC/AT input owner. Construction publishes routes against one
 * stable opaque handle. Composition owns IRQ leases and supplies electrical
 * line/A20/reset sinks; their contexts outlive this adapter. Destroy only
 * after Core has stopped dispatching, including partial-construction teardown. */
lib_status ibmpc_hardware_board_at_kbc_create(x86_core_base_machine_context *machine, ibmpc_hardware_board_at_kbc **out_controller);
void ibmpc_hardware_board_at_kbc_destroy(ibmpc_hardware_board_at_kbc *controller);
void ibmpc_hardware_board_at_kbc_bind_core_services(ibmpc_hardware_board_at_kbc *controller,
    ibmpc_hardware_board_at_kbc_irq_line irq, void *irq_context,
    void (*set_a20)(void *context, lib_bool enabled), void *a20_context,
    void (*request_reset)(void *context), void *reset_context,
    lib_u8 aux_present);
/* One selected board may bind an otherwise-unhandled KBC command family
 * during construction.  The KBC retains port and output ownership. */
lib_status ibmpc_hardware_board_at_kbc_bind_command_extension(ibmpc_hardware_board_at_kbc *controller,
    ibmpc_hardware_board_at_kbc_command_extension extension, void *context);
void ibmpc_hardware_board_at_kbc_reset(ibmpc_hardware_board_at_kbc *controller);
void ibmpc_hardware_board_at_kbc_advance(ibmpc_hardware_board_at_kbc *controller, lib_u64 elapsed_ticks);
lib_status ibmpc_hardware_board_at_kbc_ticks_until_event(const ibmpc_hardware_board_at_kbc *controller,
    lib_u64 *out_ticks);
/* Copied keyboard protocol identity, used to encode the native input stream. */
lib_u8 ibmpc_hardware_board_at_kbc_get_native_scan_set(const ibmpc_hardware_board_at_kbc *controller);
void ibmpc_hardware_board_at_kbc_set_input_port(ibmpc_hardware_board_at_kbc *controller, lib_u8 value);
void ibmpc_hardware_board_at_kbc_set_reset_output_port(ibmpc_hardware_board_at_kbc *controller, lib_u8 value);
void ibmpc_hardware_board_at_kbc_set_reset_system_flag(ibmpc_hardware_board_at_kbc *controller,
    lib_bool enabled);
void ibmpc_hardware_board_at_kbc_set_output_read_retention(ibmpc_hardware_board_at_kbc *controller, lib_bool enabled);
void ibmpc_hardware_board_at_kbc_set_reset_command_byte(ibmpc_hardware_board_at_kbc *controller, lib_u8 value);
void ibmpc_hardware_board_at_kbc_set_typematic_timing(ibmpc_hardware_board_at_kbc *controller,
    lib_u32 initial_ticks, lib_u32 repeat_ticks);
void ibmpc_hardware_board_at_kbc_set_command_response_timing(ibmpc_hardware_board_at_kbc *controller,
    lib_u32 response_ticks);
void ibmpc_hardware_board_at_kbc_set_command_response_status_polls(ibmpc_hardware_board_at_kbc *controller,
    lib_u8 status_polls);
void ibmpc_hardware_board_at_kbc_set_serial_delivery_timing(ibmpc_hardware_board_at_kbc *controller,
    lib_u32 delivery_ticks);
void ibmpc_hardware_board_at_kbc_set_output_pulse_timing(ibmpc_hardware_board_at_kbc *controller,
    lib_u32 pulse_ticks);
lib_status ibmpc_hardware_board_at_kbc_submit_native_byte(ibmpc_hardware_board_at_kbc *controller, lib_u8 byte);
lib_status ibmpc_hardware_board_at_kbc_submit_native_bytes(ibmpc_hardware_board_at_kbc *controller,
    const lib_u8 *bytes, lib_size count);
lib_status ibmpc_hardware_board_at_kbc_submit_aux_report(ibmpc_hardware_board_at_kbc *controller,
    lib_i16 delta_x, lib_i16 delta_y, lib_u8 buttons);

#endif
