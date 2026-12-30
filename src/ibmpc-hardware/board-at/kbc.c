/* Copyright 2012-2026 Neko. */
#include "lib/types/memory_interface.h"
#include "ibmpc-hardware/board-at/kbc.h"

lib_status ibmpc_hardware_board_at_kbc_create(x86_core_base_machine_context *machine, ibmpc_hardware_board_at_kbc **out_controller)
{
    ibmpc_hardware_board_at_kbc *controller;
    lib_status status;
    if (out_controller == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_controller = LIB_NULL;
    if (machine == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    controller = lib_allocate_zero(1u, sizeof(*controller));
    if (controller == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    status = ibmpc_hardware_board_at_kbc_initialize(controller, machine);
    if (status != LIB_STATUS_OK) {
        lib_release(controller);
        return status;
    }
    *out_controller = controller;
    return LIB_STATUS_OK;
}

void ibmpc_hardware_board_at_kbc_destroy(ibmpc_hardware_board_at_kbc *controller)
{
    ibmpc_hardware_board_at_kbc_finalize(controller);
    lib_release(controller);
}

lib_u8 ibmpc_hardware_board_at_kbc_get_native_scan_set(const ibmpc_hardware_board_at_kbc *controller)
{
    return ibmpc_hardware_chips_keyboard_get_signals(controller == LIB_NULL ? LIB_NULL :
        controller->connect.keyboard).scan_set;
}

static ibmpc_hardware_chips_keyboard_signals ibmpc_hardware_board_at_kbc_keyboard_inputs(void *context)
{
    ibmpc_hardware_board_at_kbc *attachment = context;
    return ibmpc_hardware_chips_keyboard_get_signals(attachment->connect.keyboard);
}

static lib_bool ibmpc_hardware_board_at_kbc_keyboard_start(void *context)
{
    ibmpc_hardware_board_at_kbc *attachment = context;
    return ibmpc_hardware_chips_keyboard_start(attachment->connect.keyboard);
}

static lib_bool ibmpc_hardware_board_at_kbc_keyboard_take_bat(void *context)
{
    ibmpc_hardware_board_at_kbc *attachment = context;
    return ibmpc_hardware_chips_keyboard_take_bat(attachment->connect.keyboard);
}

static void ibmpc_hardware_board_at_kbc_keyboard_clear_bat(void *context)
{
    ibmpc_hardware_board_at_kbc *attachment = context;
    ibmpc_hardware_chips_keyboard_clear_bat(attachment->connect.keyboard);
}

static void ibmpc_hardware_board_at_kbc_keyboard_cancel_parameter(void *context)
{
    ibmpc_hardware_board_at_kbc *attachment = context;
    ibmpc_hardware_chips_keyboard_cancel_parameter(attachment->connect.keyboard);
}

static void ibmpc_hardware_board_at_kbc_keyboard_reply(void *context, const lib_u8 *bytes, lib_u8 count)
{
    ibmpc_hardware_board_at_kbc *attachment = context;
    ibmpc_hardware_chips_kbc8042_receive_reply(attachment->chip, IBMPC_HARDWARE_CHIPS_KBC8042_OUTPUT_KEYBOARD, bytes, count);
}

static void ibmpc_hardware_board_at_kbc_keyboard_stream_reset(void *context)
{
    ibmpc_hardware_board_at_kbc *attachment = context;
    ibmpc_hardware_chips_kbc8042_reset_keyboard_stream(attachment->chip);
}

static void ibmpc_hardware_board_at_kbc_keyboard_write(void *context, lib_u8 byte)
{
    ibmpc_hardware_board_at_kbc *attachment = context;
    const ibmpc_hardware_chips_keyboard_link link = {
        ibmpc_hardware_board_at_kbc_keyboard_reply, ibmpc_hardware_board_at_kbc_keyboard_stream_reset, attachment
    };
    ibmpc_hardware_chips_keyboard_write(attachment->connect.keyboard, byte, &link);
}

static void ibmpc_hardware_board_at_kbc_aux_write(void *context, lib_u8 byte)
{
    ibmpc_hardware_board_at_kbc *attachment = context;
    ibmpc_hardware_chips_ps2mouse_reply reply;
    if (ibmpc_hardware_chips_ps2mouse_write(attachment->connect.aux_device, byte, &reply) == LIB_STATUS_OK) {
        ibmpc_hardware_chips_kbc8042_receive_reply(attachment->chip, IBMPC_HARDWARE_CHIPS_KBC8042_OUTPUT_AUX,
            reply.bytes, reply.count);
    }
}

static void ibmpc_hardware_board_at_kbc_keyboard_accepted(void *context, lib_u8 byte)
{
    ibmpc_hardware_board_at_kbc *attachment = context;
    ibmpc_hardware_chips_keyboard_note_output(attachment->connect.keyboard, byte);
}

static lib_status ibmpc_hardware_board_at_kbc_keyboard_admit(void *context, const lib_u8 *bytes,
    lib_size count, lib_u8 *output, lib_size capacity, lib_size *output_count)
{
    ibmpc_hardware_board_at_kbc *attachment = context;
    return ibmpc_hardware_chips_keyboard_admit(attachment->connect.keyboard, bytes, count,
        output, capacity, output_count);
}

static lib_bool ibmpc_hardware_board_at_kbc_keyboard_advance(void *context, lib_u64 ticks,
    lib_status (*emit)(void *context, const lib_u8 *bytes, lib_size count),
    void *emit_context)
{
    ibmpc_hardware_board_at_kbc *attachment = context;
    return ibmpc_hardware_chips_keyboard_advance(attachment->connect.keyboard, ticks, emit, emit_context);
}

static void ibmpc_hardware_board_at_kbc_irq(void *context, lib_bool auxiliary, lib_bool asserted)
{
    ibmpc_hardware_board_at_kbc *attachment = context;
    if (attachment->connect.irq != LIB_NULL)
        attachment->connect.irq(attachment->connect.irq_context, auxiliary, asserted);
}

static void ibmpc_hardware_board_at_kbc_reset_pulse(void *context)
{
    ibmpc_hardware_board_at_kbc *attachment = context;
    if (attachment->connect.request_reset != LIB_NULL) {
        attachment->connect.request_reset(attachment->connect.reset_context);
    }
}

static void ibmpc_hardware_board_at_kbc_output_port(void *context, lib_u8 value)
{
    ibmpc_hardware_board_at_kbc *attachment = context;
    if (attachment->connect.set_a20 != LIB_NULL)
        attachment->connect.set_a20(attachment->connect.a20_context,
            (value & 0x02u) != 0u);
    if ((value & 0x01u) == 0u) ibmpc_hardware_board_at_kbc_reset_pulse(context);
}

static ibmpc_hardware_chips_kbc8042_command_extension_result ibmpc_hardware_board_at_kbc_dispatch_command_extension(void *context,
    lib_u8 command, lib_u8 input_port, lib_u8 command_byte, lib_u8 *out_data)
{
    ibmpc_hardware_board_at_kbc *attachment = context;

    if (attachment == LIB_NULL || attachment->connect.command_extension == LIB_NULL)
        return IBMPC_HARDWARE_CHIPS_KBC8042_COMMAND_EXTENSION_UNHANDLED;
    return attachment->connect.command_extension(
        attachment->connect.command_extension_context, command, input_port,
        command_byte, out_data);
}

static lib_status ibmpc_hardware_board_at_kbc_port_read(void *owner, lib_u16 address, lib_u64 tick,
    lib_u32 *out_value)
{
    (void)tick;
    ibmpc_hardware_board_at_kbc *attachment = owner;
    lib_u8 value;

    if (attachment == LIB_NULL || out_value == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    value = address == 0x60u ? ibmpc_hardware_chips_kbc8042_read_data(attachment->chip) :
        ibmpc_hardware_chips_kbc8042_read_status(attachment->chip);
    *out_value = (*out_value & ~0xffu) | value;
    return LIB_STATUS_OK;
}

static lib_status ibmpc_hardware_board_at_kbc_port_write(void *owner, lib_u16 address,
    lib_u8 access_bytes, lib_u32 value)
{
    ibmpc_hardware_board_at_kbc *attachment = owner;

    (void)access_bytes;
    if (attachment == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (address == 0x60u) ibmpc_hardware_chips_kbc8042_write_data(attachment->chip, (lib_u8)value);
    else ibmpc_hardware_chips_kbc8042_write_command(attachment->chip, (lib_u8)value);
    return LIB_STATUS_OK;
}

lib_status ibmpc_hardware_board_at_kbc_initialize(ibmpc_hardware_board_at_kbc *attachment, x86_core_base_machine_context *machine)
{
    x86_core_base_machine_port_route routes[2];
    lib_status status;
    const ibmpc_hardware_chips_kbc8042_link link = {
        .keyboard_inputs = ibmpc_hardware_board_at_kbc_keyboard_inputs,
        .keyboard_start = ibmpc_hardware_board_at_kbc_keyboard_start,
        .keyboard_take_bat = ibmpc_hardware_board_at_kbc_keyboard_take_bat,
        .keyboard_clear_bat = ibmpc_hardware_board_at_kbc_keyboard_clear_bat,
        .keyboard_cancel_parameter = ibmpc_hardware_board_at_kbc_keyboard_cancel_parameter,
        .keyboard_write = ibmpc_hardware_board_at_kbc_keyboard_write,
        .aux_write = ibmpc_hardware_board_at_kbc_aux_write,
        .keyboard_accepted = ibmpc_hardware_board_at_kbc_keyboard_accepted,
        .keyboard_admit = ibmpc_hardware_board_at_kbc_keyboard_admit,
        .keyboard_advance = ibmpc_hardware_board_at_kbc_keyboard_advance,
        .irq = ibmpc_hardware_board_at_kbc_irq,
        .output_port = ibmpc_hardware_board_at_kbc_output_port,
        .command_extension = ibmpc_hardware_board_at_kbc_dispatch_command_extension,
        .context = attachment
    };

    if (attachment == LIB_NULL || machine == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    lib_memory_set(attachment, 0u, sizeof(*attachment));
    status = ibmpc_hardware_chips_keyboard_create(&attachment->connect.keyboard);
    if (status == LIB_STATUS_OK) status = ibmpc_hardware_chips_ps2mouse_create(&attachment->connect.aux_device);
    if (status == LIB_STATUS_OK) status = ibmpc_hardware_chips_kbc8042_create(&link, &attachment->chip);
    if (status != LIB_STATUS_OK) {
        ibmpc_hardware_board_at_kbc_finalize(attachment);
        return status;
    }
    routes[0] = (x86_core_base_machine_port_route) {0x60u, ibmpc_hardware_board_at_kbc_port_read,
        ibmpc_hardware_board_at_kbc_port_write, attachment, LIB_FALSE, 0u};
    routes[1] = (x86_core_base_machine_port_route) {0x64u, ibmpc_hardware_board_at_kbc_port_read,
        ibmpc_hardware_board_at_kbc_port_write, attachment, LIB_FALSE, 0u};
    status = x86_core_base_machine_install_port_routes(machine, routes, 2u);
    if (status != LIB_STATUS_OK) ibmpc_hardware_board_at_kbc_finalize(attachment);
    return status;
}

lib_status ibmpc_hardware_board_at_kbc_bind_command_extension(ibmpc_hardware_board_at_kbc *attachment,
    ibmpc_hardware_board_at_kbc_command_extension extension, void *context)
{
    if (attachment == LIB_NULL || extension == LIB_NULL || context == LIB_NULL ||
        attachment->connect.command_extension != LIB_NULL) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    attachment->connect.command_extension = extension;
    attachment->connect.command_extension_context = context;
    return LIB_STATUS_OK;
}

void ibmpc_hardware_board_at_kbc_bind_core_services(ibmpc_hardware_board_at_kbc *attachment,
    ibmpc_hardware_board_at_kbc_irq_line irq, void *irq_context,
    void (*set_a20)(void *context, lib_bool enabled), void *a20_context,
    void (*request_reset)(void *context), void *reset_context,
    lib_u8 aux_present)
{
    if (attachment == LIB_NULL) return;
    attachment->connect.irq = irq;
    attachment->connect.irq_context = irq_context;
    attachment->connect.set_a20 = set_a20;
    attachment->connect.a20_context = a20_context;
    attachment->connect.request_reset = request_reset;
    attachment->connect.reset_context = reset_context;
    ibmpc_hardware_chips_kbc8042_set_aux_present(attachment->chip, aux_present);
}

void ibmpc_hardware_board_at_kbc_reset(ibmpc_hardware_board_at_kbc *attachment)
{
    if (attachment == LIB_NULL) return;
    ibmpc_hardware_chips_keyboard_reset(attachment->connect.keyboard);
    ibmpc_hardware_chips_ps2mouse_reset(attachment->connect.aux_device);
    ibmpc_hardware_chips_kbc8042_reset(attachment->chip);
}

void ibmpc_hardware_board_at_kbc_finalize(ibmpc_hardware_board_at_kbc *attachment)
{
    if (attachment == LIB_NULL) return;
    ibmpc_hardware_chips_kbc8042_destroy(attachment->chip);
    attachment->chip = LIB_NULL;
    ibmpc_hardware_chips_keyboard_destroy(attachment->connect.keyboard);
    attachment->connect.keyboard = LIB_NULL;
    ibmpc_hardware_chips_ps2mouse_destroy(attachment->connect.aux_device);
    attachment->connect.aux_device = LIB_NULL;
}

void ibmpc_hardware_board_at_kbc_set_input_port(ibmpc_hardware_board_at_kbc *attachment, lib_u8 value)
{
    if (attachment != LIB_NULL) ibmpc_hardware_chips_kbc8042_set_input_port(attachment->chip, value);
}

void ibmpc_hardware_board_at_kbc_set_reset_output_port(ibmpc_hardware_board_at_kbc *attachment, lib_u8 value)
{
    if (attachment != LIB_NULL) ibmpc_hardware_chips_kbc8042_set_reset_output_port(attachment->chip, value);
}

void ibmpc_hardware_board_at_kbc_set_reset_system_flag(ibmpc_hardware_board_at_kbc *attachment,
    lib_bool enabled)
{
    if (attachment != LIB_NULL) ibmpc_hardware_chips_kbc8042_set_reset_system_flag(
        attachment->chip, enabled);
}

void ibmpc_hardware_board_at_kbc_set_output_read_retention(ibmpc_hardware_board_at_kbc *attachment, lib_bool enabled)
{
    if (attachment != LIB_NULL)
        ibmpc_hardware_chips_kbc8042_set_output_read_retention(attachment->chip, enabled);
}

void ibmpc_hardware_board_at_kbc_set_reset_command_byte(ibmpc_hardware_board_at_kbc *attachment, lib_u8 value)
{
    if (attachment != LIB_NULL) ibmpc_hardware_chips_kbc8042_set_reset_command_byte(
        attachment->chip, value);
}

void ibmpc_hardware_board_at_kbc_advance(ibmpc_hardware_board_at_kbc *attachment, lib_u64 ticks)
{
    if (attachment != LIB_NULL) ibmpc_hardware_chips_kbc8042_advance(attachment->chip, ticks);
}

lib_status ibmpc_hardware_board_at_kbc_ticks_until_event(const ibmpc_hardware_board_at_kbc *attachment, lib_u64 *ticks)
{
    if (attachment == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    return ibmpc_hardware_chips_kbc8042_ticks_until_event(attachment->chip, ticks);
}

void ibmpc_hardware_board_at_kbc_set_typematic_timing(ibmpc_hardware_board_at_kbc *attachment, lib_u32 initial, lib_u32 repeat)
{
    if (attachment != LIB_NULL) {
        ibmpc_hardware_chips_keyboard_set_typematic_timing(attachment->connect.keyboard, initial, repeat);
    }
}

void ibmpc_hardware_board_at_kbc_set_command_response_timing(ibmpc_hardware_board_at_kbc *attachment, lib_u32 ticks)
{
    if (attachment != LIB_NULL) ibmpc_hardware_chips_kbc8042_set_command_response_timing(attachment->chip, ticks);
}

void ibmpc_hardware_board_at_kbc_set_command_response_status_polls(ibmpc_hardware_board_at_kbc *attachment, lib_u8 polls)
{
    if (attachment != LIB_NULL) ibmpc_hardware_chips_kbc8042_set_command_response_status_polls(attachment->chip, polls);
}

void ibmpc_hardware_board_at_kbc_set_serial_delivery_timing(ibmpc_hardware_board_at_kbc *attachment, lib_u32 ticks)
{
    if (attachment != LIB_NULL) ibmpc_hardware_chips_kbc8042_set_serial_delivery_timing(attachment->chip, ticks);
}

void ibmpc_hardware_board_at_kbc_set_output_pulse_timing(ibmpc_hardware_board_at_kbc *attachment, lib_u32 ticks)
{
    if (attachment != LIB_NULL) ibmpc_hardware_chips_kbc8042_set_output_pulse_timing(attachment->chip, ticks);
}

lib_status ibmpc_hardware_board_at_kbc_submit_native_byte(ibmpc_hardware_board_at_kbc *attachment, lib_u8 byte)
{
    if (attachment == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    return ibmpc_hardware_chips_kbc8042_receive_keyboard_byte(attachment->chip, byte);
}

lib_status ibmpc_hardware_board_at_kbc_submit_native_bytes(ibmpc_hardware_board_at_kbc *attachment, const lib_u8 *bytes, lib_size count)
{
    if (attachment == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    return ibmpc_hardware_chips_kbc8042_receive_keyboard_bytes(attachment->chip, bytes, count);
}

static lib_status ibmpc_hardware_board_at_kbc_aux_packet(void *context, const lib_u8 packet[3])
{
    ibmpc_hardware_board_at_kbc *attachment = context;
    return ibmpc_hardware_chips_kbc8042_receive_aux_packet(attachment->chip, packet);
}

lib_status ibmpc_hardware_board_at_kbc_submit_aux_report(ibmpc_hardware_board_at_kbc *attachment,
    lib_i16 delta_x, lib_i16 delta_y, lib_u8 buttons)
{
    if (attachment == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (!ibmpc_hardware_chips_kbc8042_aux_enabled(attachment->chip)) return LIB_STATUS_INVALID_STATE;
    return ibmpc_hardware_chips_ps2mouse_report(attachment->connect.aux_device,
        delta_x, delta_y, buttons, ibmpc_hardware_board_at_kbc_aux_packet, attachment);
}
