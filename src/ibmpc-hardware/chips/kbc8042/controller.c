/* Copyright 2012-2026 Neko. */
#include "lib/types/memory_interface.h"
#include "ibmpc-hardware/chips/kbc8042/controller.h"
#include "ibmpc-hardware/chips/keyboard/keyboard_interface.h"

#define IBMPC_HARDWARE_CHIPS_KBC8042_COMMAND_IRQ1 0x01u
#define IBMPC_HARDWARE_CHIPS_KBC8042_COMMAND_SYSTEM 0x04u
#define IBMPC_HARDWARE_CHIPS_KBC8042_BAT_OK 0xaau

static void ibmpc_hardware_chips_kbc8042_drain_keyboard_serial(ibmpc_hardware_chips_kbc8042_device *controller);
static void ibmpc_hardware_chips_kbc8042_refresh_current_irq(ibmpc_hardware_chips_kbc8042_device *controller);

static lib_bool ibmpc_hardware_chips_kbc8042_translation_enabled(const ibmpc_hardware_chips_kbc8042_device *controller)
{
    return (controller->data.command_byte & IBMPC_HARDWARE_CHIPS_KBC8042_COMMAND_TRANSLATION) != 0u &&
        (controller->aux_present ||
        (controller->data.command_byte & IBMPC_HARDWARE_CHIPS_KBC8042_COMMAND_PC_MODE) == 0u);
}

static lib_status ibmpc_hardware_chips_kbc8042_queue_native_bytes(ibmpc_hardware_chips_kbc8042_device *controller,
    const lib_u8 *bytes, lib_size count)
{
    if (count > IBMPC_HARDWARE_CHIPS_KBC8042_KEYBOARD_SERIAL_CAPACITY -
        controller->data.keyboard_serial_count) return LIB_STATUS_NO_MEMORY;
    for (lib_size index = 0u; index < count; ++index) {
        const lib_u8 tail = (lib_u8)((controller->data.keyboard_serial_head +
            controller->data.keyboard_serial_count) % IBMPC_HARDWARE_CHIPS_KBC8042_KEYBOARD_SERIAL_CAPACITY);
        controller->data.keyboard_serial[tail] = bytes[index];
        ++controller->data.keyboard_serial_count;
    }
    if (count != 0u && controller->data.serial_delivery_ticks != 0u &&
        controller->data.serial_delivery_remaining_ticks == 0u) {
        controller->data.serial_delivery_remaining_ticks = controller->data.serial_delivery_ticks;
    }
    return LIB_STATUS_OK;
}

static void ibmpc_hardware_chips_kbc8042_deassert_irq1(ibmpc_hardware_chips_kbc8042_device *controller)
{
    if (controller == LIB_NULL || !controller->data.irq1_asserted) return;
    controller->link.irq(controller->link.context, LIB_FALSE, LIB_FALSE);
    controller->data.irq1_asserted = LIB_FALSE;
}

static void ibmpc_hardware_chips_kbc8042_deassert_irq12(ibmpc_hardware_chips_kbc8042_device *controller)
{
    if (controller == LIB_NULL || !controller->data.irq12_asserted) return;
    controller->link.irq(controller->link.context, LIB_TRUE, LIB_FALSE);
    controller->data.irq12_asserted = LIB_FALSE;
}

static lib_bool ibmpc_hardware_chips_kbc8042_keyboard_unlocked(const ibmpc_hardware_chips_kbc8042_device *controller)
{
    return (controller->data.command_byte & IBMPC_HARDWARE_CHIPS_KBC8042_COMMAND_INHIBIT_OVERRIDE) != 0u ||
        (controller->data.input_port & 0x80u) != 0u;
}

static lib_bool ibmpc_hardware_chips_kbc8042_keyboard_scan_delivery_enabled(const ibmpc_hardware_chips_kbc8042_device *controller)
{
    return (controller->data.command_byte & IBMPC_HARDWARE_CHIPS_KBC8042_COMMAND_DISABLE_KEYBOARD) == 0u &&
        ibmpc_hardware_chips_kbc8042_keyboard_unlocked(controller);
}

static lib_bool ibmpc_hardware_chips_kbc8042_keyboard_serial_queued(
    const ibmpc_hardware_chips_kbc8042_device *controller)
{
    return controller->data.keyboard_serial_count != 0u &&
        ibmpc_hardware_chips_kbc8042_keyboard_scan_delivery_enabled(controller);
}

static lib_bool ibmpc_hardware_chips_kbc8042_response_can_publish(const ibmpc_hardware_chips_kbc8042_device *controller,
    lib_bool serial_pending)
{
    return controller->data.delayed_response_count != 0u &&
        controller->data.response_status_polls_remaining == 0u &&
        !serial_pending &&
        controller->data.delayed_response_count <=
        IBMPC_HARDWARE_CHIPS_KBC8042_FIFO_CAPACITY - controller->data.fifo_count;
}

static void ibmpc_hardware_chips_kbc8042_set_command_byte(ibmpc_hardware_chips_kbc8042_device *controller,
    lib_u8 value)
{
    const lib_u8 previous_command_byte = controller->data.command_byte;
    const lib_bool keyboard_clock_was_enabled =
        (previous_command_byte & IBMPC_HARDWARE_CHIPS_KBC8042_COMMAND_DISABLE_KEYBOARD) == 0u;

    controller->data.command_byte = value & 0x7du;
    if (controller->aux_present) {
        controller->data.command_byte |= value & IBMPC_HARDWARE_CHIPS_KBC8042_COMMAND_IRQ12;
    }
    controller->data.aux_enabled = controller->aux_present &&
        (controller->data.command_byte & IBMPC_HARDWARE_CHIPS_KBC8042_COMMAND_DISABLE_AUX) == 0u;
    /* The IBM AT keyboard starts BAT when the controller first either raises
     * the command-byte inhibit override (45h -> 4Dh) or releases a previously
     * held clock while the board switch permits the interface (AEh).  The
     * switch is an input observation; it is not a synthetic data-line state. */
    if ((controller->data.command_byte & IBMPC_HARDWARE_CHIPS_KBC8042_COMMAND_DISABLE_KEYBOARD) == 0u &&
        (((previous_command_byte & IBMPC_HARDWARE_CHIPS_KBC8042_COMMAND_INHIBIT_OVERRIDE) == 0u &&
            (controller->data.command_byte & IBMPC_HARDWARE_CHIPS_KBC8042_COMMAND_INHIBIT_OVERRIDE) != 0u) ||
         (!keyboard_clock_was_enabled &&
            (controller->data.input_port & 0x80u) != 0u))) {
        if (controller->link.keyboard_start(controller->link.context)) {
            ibmpc_hardware_chips_kbc8042_advance(controller, 0u);
        }
    }
    ibmpc_hardware_chips_kbc8042_refresh_current_irq(controller);
}

static void ibmpc_hardware_chips_kbc8042_refresh_current_irq(ibmpc_hardware_chips_kbc8042_device *controller)
{
    ibmpc_hardware_chips_kbc8042_origin origin;

    if (controller == LIB_NULL || controller->data.fifo_count == 0u) {
        ibmpc_hardware_chips_kbc8042_deassert_irq1(controller);
        ibmpc_hardware_chips_kbc8042_deassert_irq12(controller);
        return;
    }
    origin = controller->data.fifo_origin[controller->data.fifo_head];
    if (origin == IBMPC_HARDWARE_CHIPS_KBC8042_OUTPUT_KEYBOARD ||
        (!controller->aux_present && origin == IBMPC_HARDWARE_CHIPS_KBC8042_OUTPUT_CONTROLLER)) {
        ibmpc_hardware_chips_kbc8042_deassert_irq12(controller);
        /* ADh inhibits new keyboard serial input.  It does not suppress an
         * already-generated keyboard-controller reply: IBM's POST sends ADh,
         * resets the keyboard, then waits for BAT AAh through IRQ1. */
        if (!controller->data.irq1_asserted &&
            (controller->data.command_byte & IBMPC_HARDWARE_CHIPS_KBC8042_COMMAND_IRQ1) != 0u) {
            controller->link.irq(controller->link.context, LIB_FALSE, LIB_TRUE);
            controller->data.irq1_asserted = LIB_TRUE;
        }
    } else if (origin == IBMPC_HARDWARE_CHIPS_KBC8042_OUTPUT_AUX) {
        ibmpc_hardware_chips_kbc8042_deassert_irq1(controller);
        if (!controller->data.irq12_asserted && controller->aux_present &&
            controller->data.aux_enabled &&
            (controller->data.command_byte & IBMPC_HARDWARE_CHIPS_KBC8042_COMMAND_IRQ12) != 0u &&
            (controller->data.command_byte & IBMPC_HARDWARE_CHIPS_KBC8042_COMMAND_DISABLE_AUX) == 0u) {
            controller->link.irq(controller->link.context, LIB_TRUE, LIB_TRUE);
            controller->data.irq12_asserted = LIB_TRUE;
        }
    } else {
        ibmpc_hardware_chips_kbc8042_deassert_irq1(controller);
        ibmpc_hardware_chips_kbc8042_deassert_irq12(controller);
    }
}

static void ibmpc_hardware_chips_kbc8042_flush_output(ibmpc_hardware_chips_kbc8042_device *controller)
{
    if (controller == LIB_NULL) return;
    controller->data.fifo_head = 0u;
    controller->data.fifo_count = 0u;
    controller->data.special_read_pending = LIB_FALSE;
    ibmpc_hardware_chips_kbc8042_reset_keyboard_stream(controller);
    controller->data.delayed_response_count = 0u;
    controller->data.delayed_response_index = 0u;
    controller->data.response_remaining_ticks = 0u;
    controller->data.response_status_polls_remaining = 0u;
    controller->link.keyboard_clear_bat(controller->link.context);
    ibmpc_hardware_chips_kbc8042_deassert_irq1(controller);
    ibmpc_hardware_chips_kbc8042_deassert_irq12(controller);
}

static lib_status ibmpc_hardware_chips_kbc8042_enqueue(ibmpc_hardware_chips_kbc8042_device *controller, lib_u8 value,
    ibmpc_hardware_chips_kbc8042_origin origin)
{
    lib_u8 tail;

    if (controller == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (controller->data.fifo_count >= IBMPC_HARDWARE_CHIPS_KBC8042_FIFO_CAPACITY) {
        return LIB_STATUS_INVALID_STATE;
    }
    tail = (lib_u8)((controller->data.fifo_head +
        controller->data.fifo_count) % IBMPC_HARDWARE_CHIPS_KBC8042_FIFO_CAPACITY);
    controller->data.fifo[tail] = value;
    controller->data.fifo_origin[tail] = origin;
    ++controller->data.fifo_count;
    if (controller->data.fifo_count == 1u) {
        controller->data.special_read_pending = LIB_FALSE;
        controller->data.output_inhibit_released =
            (controller->data.input_port & 0x80u) != 0u;
    }
    if (origin == IBMPC_HARDWARE_CHIPS_KBC8042_OUTPUT_KEYBOARD) {
        controller->link.keyboard_accepted(controller->link.context, value);
    }
    ibmpc_hardware_chips_kbc8042_refresh_current_irq(controller);
    return LIB_STATUS_OK;
}

static void ibmpc_hardware_chips_kbc8042_schedule_response(ibmpc_hardware_chips_kbc8042_device *controller,
    const lib_u8 *bytes, lib_u8 count, ibmpc_hardware_chips_kbc8042_origin origin)
{
    lib_u8 index;

    if (controller == LIB_NULL || bytes == LIB_NULL || count == 0u ||
        count > IBMPC_HARDWARE_CHIPS_KBC8042_RESPONSE_CAPACITY ||
        controller->data.delayed_response_count != 0u) return;
    for (index = 0u; index < count; ++index) {
        controller->data.delayed_response[index] = bytes[index];
    }
    controller->data.delayed_response_count = count;
    controller->data.delayed_response_index = 0u;
    controller->data.delayed_response_origin = origin;
    controller->data.response_remaining_ticks =
        controller->data.command_response_ticks;
    /* A response must not become visible until the host has observed the
     * completed write.  The 5170 ROM's shared command routine deliberately
     * flushes an already-full output buffer before it starts waiting for a
     * reply; this applies to keyboard ACK as well as controller self-test
     * output.  One configured status poll is the profile-owned L2 ordering
     * contract, not a separate keyboard path. */
    controller->data.response_status_polls_remaining =
        controller->data.command_response_status_polls;

    /* The response bytes remain KBC-owned until the guest-visible FIFO has
     * room.  A full rapid-typeahead FIFO must delay a command reply, never
     * silently discard it.  A zero delay still drains synchronously for
     * controller commands that are observed in the same I/O sequence. */
    if (controller->data.command_response_ticks == 0u &&
        controller->data.response_status_polls_remaining == 0u) {
        ibmpc_hardware_chips_kbc8042_advance(controller, 0u);
    }
}

static void ibmpc_hardware_chips_kbc8042_schedule_response_byte(ibmpc_hardware_chips_kbc8042_device *controller,
    lib_u8 value, ibmpc_hardware_chips_kbc8042_origin origin)
{
    ibmpc_hardware_chips_kbc8042_schedule_response(controller, &value, 1u, origin);
}

static lib_status ibmpc_hardware_chips_kbc8042_enqueue_set1_pause(ibmpc_hardware_chips_kbc8042_device *controller)
{
    static const lib_u8 pause[] = { 0xe1u, 0x1du, 0x45u,
        0xe1u, 0x9du, 0xc5u };
    lib_size index;

    if (controller == LIB_NULL || IBMPC_HARDWARE_CHIPS_KBC8042_FIFO_CAPACITY -
        controller->data.fifo_count < sizeof(pause)) return LIB_STATUS_INVALID_STATE;
    for (index = 0u; index < sizeof(pause); ++index) {
        (void)ibmpc_hardware_chips_kbc8042_enqueue(controller, pause[index],
            IBMPC_HARDWARE_CHIPS_KBC8042_OUTPUT_KEYBOARD);
    }
    return LIB_STATUS_OK;
}

static lib_status ibmpc_hardware_chips_kbc8042_translate_set2_byte(ibmpc_hardware_chips_kbc8042_device *controller,
    lib_u8 native_byte)
{
    static const lib_u8 pause_set2[] = { 0xe1u, 0x14u, 0x77u,
        0xe1u, 0xf0u, 0x14u, 0xf0u, 0x77u };
    lib_bool known;
    lib_u8 translated;

    if (controller == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (controller->data.set2_pause_count != 0u || native_byte == 0xe1u) {
        if (controller->data.set2_pause_count >=
            sizeof(controller->data.set2_pause_bytes)) return LIB_STATUS_INVALID_STATE;
        controller->data.set2_pause_bytes[controller->data.set2_pause_count++] = native_byte;
        if (controller->data.set2_pause_count <
            sizeof(controller->data.set2_pause_bytes)) return LIB_STATUS_OK;
        controller->data.set2_pause_count = 0u;
        if (lib_memory_compare(controller->data.set2_pause_bytes, pause_set2,
                sizeof(pause_set2)) != 0) return LIB_STATUS_UNSUPPORTED;
        return ibmpc_hardware_chips_kbc8042_enqueue_set1_pause(controller);
    }
    if (native_byte == 0xe0u) {
        return ibmpc_hardware_chips_kbc8042_enqueue(controller, native_byte,
            IBMPC_HARDWARE_CHIPS_KBC8042_OUTPUT_KEYBOARD);
    }
    if (native_byte == 0xf0u) {
        controller->data.set2_break_pending = LIB_TRUE;
        return LIB_STATUS_OK;
    }
    translated = ibmpc_hardware_chips_keyboard_set2_to_set1(native_byte, &known);
    if (!known) return LIB_STATUS_UNSUPPORTED;
    if (controller->data.set2_break_pending) translated |= 0x80u;
    controller->data.set2_break_pending = LIB_FALSE;
    return ibmpc_hardware_chips_kbc8042_enqueue(controller, translated,
        IBMPC_HARDWARE_CHIPS_KBC8042_OUTPUT_KEYBOARD);
}

static void ibmpc_hardware_chips_kbc8042_drain_keyboard_serial(ibmpc_hardware_chips_kbc8042_device *controller)
{
    ibmpc_hardware_chips_keyboard_signals keyboard;
    lib_u8 native_byte;
    lib_status status;

    /* The keyboard serial stream may have private backlog, but only one
     * scan byte may enter the controller output path at a time. Firmware
     * such as the 5170 POST disables the keyboard and clears one OBF byte. */
    if (controller == LIB_NULL || controller->data.fifo_count != 0u ||
        controller->data.serial_delivery_remaining_ticks != 0u ||
        !ibmpc_hardware_chips_kbc8042_keyboard_serial_queued(controller)) return;
    keyboard = controller->link.keyboard_inputs(controller->link.context);
    if (!keyboard.scanning) return;
    native_byte = controller->data.keyboard_serial[
        controller->data.keyboard_serial_head];
    if (keyboard.scan_set == 2u && ibmpc_hardware_chips_kbc8042_translation_enabled(controller)) {
        status = ibmpc_hardware_chips_kbc8042_translate_set2_byte(controller, native_byte);
    } else {
        status = ibmpc_hardware_chips_kbc8042_enqueue(controller, native_byte,
            IBMPC_HARDWARE_CHIPS_KBC8042_OUTPUT_KEYBOARD);
    }
    if (status != LIB_STATUS_OK && status != LIB_STATUS_UNSUPPORTED) return;
    controller->data.keyboard_serial_head = (lib_u8)(
        (controller->data.keyboard_serial_head + 1u) % IBMPC_HARDWARE_CHIPS_KBC8042_KEYBOARD_SERIAL_CAPACITY);
    --controller->data.keyboard_serial_count;
    controller->data.serial_delivery_remaining_ticks = controller->data.serial_delivery_ticks;
}

static lib_u8 ibmpc_hardware_chips_kbc8042_dequeue(ibmpc_hardware_chips_kbc8042_device *controller)
{
    lib_u8 value = 0u;
    ibmpc_hardware_chips_kbc8042_origin origin;

    if (controller == LIB_NULL) return 0u;
    if (controller->data.fifo_count == 0u)
        return controller->retain_output_read ? controller->data.last_output_read : 0u;
    value = controller->data.fifo[controller->data.fifo_head];
    controller->data.last_output_read = value;
    origin = controller->data.fifo_origin[controller->data.fifo_head];
    controller->data.fifo_head = (lib_u8)((controller->data.fifo_head + 1u) %
        IBMPC_HARDWARE_CHIPS_KBC8042_FIFO_CAPACITY);
    --controller->data.fifo_count;
    if (controller->data.fifo_count != 0u) {
        controller->data.output_inhibit_released =
            (controller->data.input_port & 0x80u) != 0u;
    }
    /* Reading 60h acknowledges exactly the current origin. A queued successor
     * gets a fresh edge only after promotion through the one PIC boundary. */
    if (origin == IBMPC_HARDWARE_CHIPS_KBC8042_OUTPUT_KEYBOARD ||
        (!controller->aux_present && origin == IBMPC_HARDWARE_CHIPS_KBC8042_OUTPUT_CONTROLLER)) {
        ibmpc_hardware_chips_kbc8042_deassert_irq1(controller);
    } else if (origin == IBMPC_HARDWARE_CHIPS_KBC8042_OUTPUT_AUX) {
        ibmpc_hardware_chips_kbc8042_deassert_irq12(controller);
    }
    ibmpc_hardware_chips_kbc8042_refresh_current_irq(controller);
    /* Consuming ACK makes its pending BAT eligible for the empty output
     * buffer. PIC masking/delivery owns when the resulting IRQ is serviced. */
    ibmpc_hardware_chips_kbc8042_advance(controller, 0u);
    ibmpc_hardware_chips_kbc8042_drain_keyboard_serial(controller);
    return value;
}

static lib_u8 ibmpc_hardware_chips_kbc8042_status(const ibmpc_hardware_chips_kbc8042_device *controller)
{
    lib_u8 status = 0u;

    if (controller == LIB_NULL) return status;
    if (controller->data.fifo_count != 0u) status |= IBMPC_HARDWARE_CHIPS_KBC8042_STATUS_OBF;
    if (controller->data.input_buffer_full) status |= IBMPC_HARDWARE_CHIPS_KBC8042_STATUS_IBF;
    if ((controller->data.command_byte & IBMPC_HARDWARE_CHIPS_KBC8042_COMMAND_SYSTEM) != 0u) {
        status |= IBMPC_HARDWARE_CHIPS_KBC8042_STATUS_SYS;
    }
    if (controller->data.last_write_command) status |= IBMPC_HARDWARE_CHIPS_KBC8042_STATUS_CD;
    if (controller->data.output_inhibit_released) status |= IBMPC_HARDWARE_CHIPS_KBC8042_STATUS_INHIBIT;
    if (controller->data.fifo_count != 0u &&
        controller->data.fifo_origin[controller->data.fifo_head] ==
            IBMPC_HARDWARE_CHIPS_KBC8042_OUTPUT_AUX) status |= IBMPC_HARDWARE_CHIPS_KBC8042_STATUS_AUX;
    return status;
}

static void ibmpc_hardware_chips_kbc8042_apply_output_port(ibmpc_hardware_chips_kbc8042_device *controller, lib_u8 value)
{
    if (controller == LIB_NULL) return;
    controller->data.output_port = value;
    controller->link.output_port(controller->link.context,
        value & (lib_u8)~controller->data.output_pulse_mask);
}

void ibmpc_hardware_chips_kbc8042_receive_reply(ibmpc_hardware_chips_kbc8042_device *controller,
    ibmpc_hardware_chips_kbc8042_origin origin, const lib_u8 *bytes, lib_u8 count)
{
    lib_u8 translated[3];

    /* Identity translation belongs to the controller, not the keyboard. */
    if (controller == LIB_NULL || bytes == LIB_NULL) return;
    if (origin == IBMPC_HARDWARE_CHIPS_KBC8042_OUTPUT_KEYBOARD && count == 3u && bytes[0] == 0xfau && bytes[1] == 0xabu &&
        bytes[2] == 0x83u &&
        ibmpc_hardware_chips_kbc8042_translation_enabled(controller)) {
        lib_memory_copy(translated, bytes, sizeof(translated));
        translated[2] = 0x41u;
        bytes = translated;
    }
    ibmpc_hardware_chips_kbc8042_schedule_response(controller, bytes, count, origin);
}

void ibmpc_hardware_chips_kbc8042_reset_keyboard_stream(ibmpc_hardware_chips_kbc8042_device *controller)
{
    if (controller == LIB_NULL) return;
    controller->data.keyboard_serial_head = 0u;
    controller->data.keyboard_serial_count = 0u;
    controller->data.serial_delivery_remaining_ticks = 0u;
    controller->data.set2_break_pending = LIB_FALSE;
    controller->data.set2_pause_count = 0u;
}

void ibmpc_hardware_chips_kbc8042_set_input_port(ibmpc_hardware_chips_kbc8042_device *controller, lib_u8 value)
{
    if (controller != LIB_NULL) controller->data.input_port = value;
}

void ibmpc_hardware_chips_kbc8042_set_test_inputs(ibmpc_hardware_chips_kbc8042_device *controller, lib_u8 value)
{
    if (controller != LIB_NULL) controller->data.test_inputs = value & 0x03u;
}

lib_u8 ibmpc_hardware_chips_kbc8042_read_data(ibmpc_hardware_chips_kbc8042_device *controller)
{
    if (controller != LIB_NULL && controller->data.special_read_pending) {
        controller->data.special_read_pending = LIB_FALSE;
        return controller->data.special_read_data;
    }
    return ibmpc_hardware_chips_kbc8042_dequeue(controller);
}

lib_u8 ibmpc_hardware_chips_kbc8042_read_status(ibmpc_hardware_chips_kbc8042_device *controller)
{
    lib_u8 status;
    status = ibmpc_hardware_chips_kbc8042_status(controller);
    if (controller != LIB_NULL && controller->data.delayed_response_count != 0u &&
        controller->data.response_remaining_ticks == 0u &&
        controller->data.response_status_polls_remaining != 0u) {
        --controller->data.response_status_polls_remaining;
        if (controller->data.response_status_polls_remaining == 0u) {
            ibmpc_hardware_chips_kbc8042_advance(controller, 0u);
        }
    }
    return status;
}

void ibmpc_hardware_chips_kbc8042_write_data(ibmpc_hardware_chips_kbc8042_device *controller, lib_u8 value)
{
    if (controller == LIB_NULL) return;
    controller->data.input_buffer_full = LIB_TRUE;
    controller->data.last_write_command = LIB_FALSE;
    switch (controller->data.pending_write) {
    case IBMPC_HARDWARE_CHIPS_KBC8042_PENDING_COMMAND_BYTE:
    {
        controller->data.pending_write = IBMPC_HARDWARE_CHIPS_KBC8042_PENDING_NONE;
        ibmpc_hardware_chips_kbc8042_set_command_byte(controller, value);
        break;
    }
    case IBMPC_HARDWARE_CHIPS_KBC8042_PENDING_OUTPUT_PORT:
        ibmpc_hardware_chips_kbc8042_apply_output_port(controller, value);
        controller->data.pending_write = IBMPC_HARDWARE_CHIPS_KBC8042_PENDING_NONE;
        break;
    case IBMPC_HARDWARE_CHIPS_KBC8042_PENDING_AUX_DEVICE:
        controller->data.pending_write = IBMPC_HARDWARE_CHIPS_KBC8042_PENDING_NONE;
        controller->link.aux_write(controller->link.context, value);
        break;
    case IBMPC_HARDWARE_CHIPS_KBC8042_PENDING_AUX_DISCARD:
        controller->data.pending_write = IBMPC_HARDWARE_CHIPS_KBC8042_PENDING_NONE;
        break;
    default:
        controller->link.keyboard_write(controller->link.context, value);
        break;
    }
    controller->data.input_buffer_full = LIB_FALSE;
}

void ibmpc_hardware_chips_kbc8042_write_command(ibmpc_hardware_chips_kbc8042_device *controller, lib_u8 command)
{
    if (controller == LIB_NULL) return;
    controller->data.input_buffer_full = LIB_TRUE;
    controller->data.last_write_command = LIB_TRUE;
    switch (command) {
    case 0x20u:
        ibmpc_hardware_chips_kbc8042_schedule_response_byte(controller,
            controller->data.command_byte, IBMPC_HARDWARE_CHIPS_KBC8042_OUTPUT_CONTROLLER);
        break;
    case 0x60u:
        controller->link.keyboard_cancel_parameter(controller->link.context);
        controller->data.pending_write = IBMPC_HARDWARE_CHIPS_KBC8042_PENDING_COMMAND_BYTE;
        break;
    case 0xaau:
        /* The controller self-test leaves the keyboard interface inhibited. */
        ibmpc_hardware_chips_kbc8042_flush_output(controller);
        controller->data.pending_write = IBMPC_HARDWARE_CHIPS_KBC8042_PENDING_NONE;
        ibmpc_hardware_chips_kbc8042_set_command_byte(controller,
            controller->data.command_byte | IBMPC_HARDWARE_CHIPS_KBC8042_COMMAND_DISABLE_KEYBOARD);
        controller->data.command_byte |= IBMPC_HARDWARE_CHIPS_KBC8042_COMMAND_SYSTEM;
        ibmpc_hardware_chips_kbc8042_schedule_response_byte(controller, 0x55u,
            IBMPC_HARDWARE_CHIPS_KBC8042_OUTPUT_CONTROLLER);
        break;
    case 0xabu:
        ibmpc_hardware_chips_kbc8042_schedule_response_byte(controller, 0x00u,
            IBMPC_HARDWARE_CHIPS_KBC8042_OUTPUT_CONTROLLER);
        break;
    case 0xadu:
        ibmpc_hardware_chips_kbc8042_set_command_byte(controller,
            controller->data.command_byte | IBMPC_HARDWARE_CHIPS_KBC8042_COMMAND_DISABLE_KEYBOARD);
        break;
    case 0xaeu:
        ibmpc_hardware_chips_kbc8042_set_command_byte(controller,
            controller->data.command_byte & ~IBMPC_HARDWARE_CHIPS_KBC8042_COMMAND_DISABLE_KEYBOARD);
        break;
    case 0xa7u:
        if (!controller->aux_present) break;
        controller->data.aux_enabled = LIB_FALSE;
        controller->data.command_byte |= IBMPC_HARDWARE_CHIPS_KBC8042_COMMAND_DISABLE_AUX;
        ibmpc_hardware_chips_kbc8042_refresh_current_irq(controller);
        break;
    case 0xa8u:
        if (!controller->aux_present) break;
        controller->data.aux_enabled = controller->aux_present;
        controller->data.command_byte &= ~IBMPC_HARDWARE_CHIPS_KBC8042_COMMAND_DISABLE_AUX;
        ibmpc_hardware_chips_kbc8042_refresh_current_irq(controller);
        break;
    case 0xa9u:
        ibmpc_hardware_chips_kbc8042_schedule_response_byte(controller,
            controller->aux_present ? 0x00u : 0x01u,
            IBMPC_HARDWARE_CHIPS_KBC8042_OUTPUT_CONTROLLER);
        break;
    case 0xc0u:
        ibmpc_hardware_chips_kbc8042_schedule_response_byte(controller,
            controller->data.input_port, IBMPC_HARDWARE_CHIPS_KBC8042_OUTPUT_CONTROLLER);
        break;
    case 0xd0u:
        ibmpc_hardware_chips_kbc8042_schedule_response_byte(controller,
            controller->data.output_port, IBMPC_HARDWARE_CHIPS_KBC8042_OUTPUT_CONTROLLER);
        break;
    case 0xd1u:
        controller->link.keyboard_cancel_parameter(controller->link.context);
        controller->data.pending_write = IBMPC_HARDWARE_CHIPS_KBC8042_PENDING_OUTPUT_PORT;
        break;
    case 0xd4u:
        controller->link.keyboard_cancel_parameter(controller->link.context);
        controller->data.pending_write = controller->aux_present ?
            IBMPC_HARDWARE_CHIPS_KBC8042_PENDING_AUX_DEVICE :
            IBMPC_HARDWARE_CHIPS_KBC8042_PENDING_AUX_DISCARD;
        break;
    case 0xe0u:
        ibmpc_hardware_chips_kbc8042_schedule_response_byte(controller,
            controller->data.test_inputs, IBMPC_HARDWARE_CHIPS_KBC8042_OUTPUT_CONTROLLER);
        break;
    default:
        if (controller->link.command_extension != LIB_NULL) {
            lib_u8 extension_data = 0u;
            const ibmpc_hardware_chips_kbc8042_command_extension_result extension =
                controller->link.command_extension(controller->link.context,
                    command, controller->data.input_port,
                    controller->data.command_byte, &extension_data);

            if (extension == IBMPC_HARDWARE_CHIPS_KBC8042_COMMAND_EXTENSION_SPECIAL_READ) {
                /* A special read owns only an empty output port. Published
                 * bytes retain their data and interrupt acknowledgement. */
                if (controller->data.fifo_count == 0u) {
                    controller->data.special_read_data = extension_data;
                    controller->data.special_read_pending = LIB_TRUE;
                }
                break;
            }
            if (extension == IBMPC_HARDWARE_CHIPS_KBC8042_COMMAND_EXTENSION_HANDLED) break;
        }
        if (command >= 0xf0u && command != 0xffu) {
            controller->data.output_pulse_mask |= (lib_u8)(~command & 0x0fu);
            controller->data.output_pulse_remaining_ticks =
                controller->data.output_pulse_ticks;
            ibmpc_hardware_chips_kbc8042_apply_output_port(controller, controller->data.output_port);
            if (controller->data.output_pulse_remaining_ticks == 0u) {
                controller->data.output_pulse_mask = 0u;
                ibmpc_hardware_chips_kbc8042_apply_output_port(controller, controller->data.output_port);
            }
        }
        break;
    }
    controller->data.input_buffer_full = LIB_FALSE;
}

void ibmpc_hardware_chips_kbc8042_set_reset_output_port(ibmpc_hardware_chips_kbc8042_device *controller,
    lib_u8 value)
{
    if (controller == LIB_NULL) return;
    controller->reset_output_port = value;
    ibmpc_hardware_chips_kbc8042_apply_output_port(controller, value);
}

void ibmpc_hardware_chips_kbc8042_set_reset_system_flag(ibmpc_hardware_chips_kbc8042_device *controller,
    lib_bool enabled)
{
    if (controller == LIB_NULL) return;
    controller->reset_system_flag = enabled;
    if (enabled) {
        controller->data.command_byte |= IBMPC_HARDWARE_CHIPS_KBC8042_COMMAND_SYSTEM;
    } else {
        controller->data.command_byte &= (lib_u8)~IBMPC_HARDWARE_CHIPS_KBC8042_COMMAND_SYSTEM;
    }
}

void ibmpc_hardware_chips_kbc8042_set_output_read_retention(ibmpc_hardware_chips_kbc8042_device *controller, lib_bool enabled)
{
    if (controller != LIB_NULL) controller->retain_output_read = enabled;
}

void ibmpc_hardware_chips_kbc8042_set_reset_command_byte(ibmpc_hardware_chips_kbc8042_device *controller, lib_u8 value)
{
    if (controller == LIB_NULL) return;
    controller->reset_command_byte_configured = LIB_TRUE;
    controller->reset_command_byte = value;
}

void ibmpc_hardware_chips_kbc8042_reset(ibmpc_hardware_chips_kbc8042_device *controller)
{
    lib_u32 command_response_ticks;
    lib_u8 command_response_status_polls;
    lib_u32 serial_delivery_ticks;
    lib_u32 output_pulse_ticks;

    if (controller == LIB_NULL) return;
    command_response_ticks = controller->data.command_response_ticks;
    command_response_status_polls =
        controller->data.command_response_status_polls;
    serial_delivery_ticks = controller->data.serial_delivery_ticks;
    output_pulse_ticks = controller->data.output_pulse_ticks;
    lib_memory_set(&controller->data, 0u, sizeof(controller->data));
    controller->data.command_response_ticks = command_response_ticks;
    controller->data.command_response_status_polls =
        command_response_status_polls;
    controller->data.serial_delivery_ticks = serial_delivery_ticks;
    controller->data.output_pulse_ticks = output_pulse_ticks;
    controller->link.irq(controller->link.context, LIB_FALSE, LIB_FALSE);
    controller->link.irq(controller->link.context, LIB_TRUE, LIB_FALSE);
    controller->data.command_byte = IBMPC_HARDWARE_CHIPS_KBC8042_COMMAND_IRQ1 |
        (controller->aux_present ? IBMPC_HARDWARE_CHIPS_KBC8042_COMMAND_IRQ12 : 0u) |
        IBMPC_HARDWARE_CHIPS_KBC8042_COMMAND_TRANSLATION;
    if (controller->reset_system_flag) {
        controller->data.command_byte |= IBMPC_HARDWARE_CHIPS_KBC8042_COMMAND_SYSTEM;
    }
    if (controller->reset_command_byte_configured)
        controller->data.command_byte = controller->reset_command_byte;
    controller->data.output_port = controller->reset_output_port;
    controller->data.aux_enabled = controller->aux_present &&
        (controller->data.command_byte & IBMPC_HARDWARE_CHIPS_KBC8042_COMMAND_DISABLE_AUX) == 0u;
    controller->data.input_port = 0x80u;
    controller->data.output_inhibit_released = LIB_TRUE;
    ibmpc_hardware_chips_kbc8042_apply_output_port(controller, controller->data.output_port);
}

static lib_status ibmpc_hardware_chips_kbc8042_repeat(void *context, const lib_u8 *bytes,
    lib_size count)
{
    return ibmpc_hardware_chips_kbc8042_queue_native_bytes(context, bytes, count);
}

static lib_bool ibmpc_hardware_chips_kbc8042_repeat_can_publish(const ibmpc_hardware_chips_kbc8042_device *controller,
    ibmpc_hardware_chips_keyboard_signals keyboard)
{
    return keyboard.repeat_bytes != 0u &&
        keyboard.scanning && ibmpc_hardware_chips_kbc8042_keyboard_scan_delivery_enabled(controller) &&
        keyboard.repeat_bytes <= IBMPC_HARDWARE_CHIPS_KBC8042_KEYBOARD_SERIAL_CAPACITY -
            controller->data.keyboard_serial_count;
}

void ibmpc_hardware_chips_kbc8042_advance(ibmpc_hardware_chips_kbc8042_device *controller, lib_u64 elapsed_ticks)
{
    ibmpc_hardware_chips_keyboard_signals keyboard;
    lib_bool response_pending;

    if (controller == LIB_NULL) return;
    if (controller->data.output_pulse_mask != 0u) {
        if (elapsed_ticks < controller->data.output_pulse_remaining_ticks) {
            controller->data.output_pulse_remaining_ticks -= (lib_u32)elapsed_ticks;
        } else {
            controller->data.output_pulse_remaining_ticks = 0u;
            controller->data.output_pulse_mask = 0u;
            ibmpc_hardware_chips_kbc8042_apply_output_port(controller, controller->data.output_port);
        }
    }
    if (elapsed_ticks < controller->data.serial_delivery_remaining_ticks) {
        controller->data.serial_delivery_remaining_ticks -= (lib_u32)elapsed_ticks;
    } else if (controller->data.serial_delivery_remaining_ticks != 0u ||
        controller->data.keyboard_serial_count != 0u) {
        controller->data.serial_delivery_remaining_ticks = 0u;
        ibmpc_hardware_chips_kbc8042_drain_keyboard_serial(controller);
    }
    response_pending = controller->data.delayed_response_count != 0u;
    if (response_pending) {
        if (elapsed_ticks < controller->data.response_remaining_ticks) {
            controller->data.response_remaining_ticks -= (lib_u32)elapsed_ticks;
        } else {
            controller->data.response_remaining_ticks = 0u;
            if (ibmpc_hardware_chips_kbc8042_response_can_publish(controller,
                    controller->data.response_status_polls_remaining == 0u &&
                    ibmpc_hardware_chips_kbc8042_keyboard_serial_queued(controller) &&
                    controller->link.keyboard_inputs(controller->link.context).scanning)) {
                while (controller->data.delayed_response_index <
                        controller->data.delayed_response_count) {
                    (void)ibmpc_hardware_chips_kbc8042_enqueue(controller,
                        controller->data.delayed_response[
                            controller->data.delayed_response_index],
                        controller->data.delayed_response_origin);
                    ++controller->data.delayed_response_index;
                }
                controller->data.delayed_response_count = 0u;
                controller->data.delayed_response_index = 0u;
            }
        }
    }
    keyboard = controller->link.keyboard_inputs(controller->link.context);
    if (!response_pending && controller->data.fifo_count == 0u &&
        keyboard.bat_ready && controller->link.keyboard_take_bat(controller->link.context)) {
        (void)ibmpc_hardware_chips_kbc8042_enqueue(controller, IBMPC_HARDWARE_CHIPS_KBC8042_BAT_OK,
            IBMPC_HARDWARE_CHIPS_KBC8042_OUTPUT_KEYBOARD);
        keyboard = controller->link.keyboard_inputs(controller->link.context);
    }
    if (ibmpc_hardware_chips_kbc8042_repeat_can_publish(controller, keyboard) &&
        controller->link.keyboard_advance(controller->link.context, elapsed_ticks,
            ibmpc_hardware_chips_kbc8042_repeat, controller)) {
        ibmpc_hardware_chips_kbc8042_drain_keyboard_serial(controller);
    }
}

lib_status ibmpc_hardware_chips_kbc8042_ticks_until_event(const ibmpc_hardware_chips_kbc8042_device *controller,
    lib_u64 *out_ticks)
{
    lib_u64 ticks = LIB_UINT64_MAX;
    ibmpc_hardware_chips_keyboard_signals keyboard;
    lib_bool serial_pending;

    if (controller == LIB_NULL || out_ticks == LIB_NULL) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    keyboard = controller->link.keyboard_inputs(controller->link.context);
    serial_pending = keyboard.scanning && ibmpc_hardware_chips_kbc8042_keyboard_serial_queued(controller);
    if (controller->data.output_pulse_mask != 0u)
        ticks = controller->data.output_pulse_remaining_ticks;
    if (serial_pending && controller->data.fifo_count == 0u) {
        if (controller->data.serial_delivery_remaining_ticks < ticks)
            ticks = controller->data.serial_delivery_remaining_ticks;
    }
    if (keyboard.bat_ready && controller->data.fifo_count == 0u &&
        controller->data.delayed_response_count == 0u) {
        ticks = 0u;
    }
    if (ibmpc_hardware_chips_kbc8042_response_can_publish(controller, serial_pending) &&
        controller->data.response_remaining_ticks < ticks) {
        ticks = controller->data.response_remaining_ticks;
    }
    if (ibmpc_hardware_chips_kbc8042_repeat_can_publish(controller, keyboard) &&
        keyboard.repeat_ticks < ticks) {
        ticks = keyboard.repeat_ticks;
    }
    if (ticks == LIB_UINT64_MAX) return LIB_STATUS_INVALID_STATE;
    *out_ticks = ticks;
    return LIB_STATUS_OK;
}

void ibmpc_hardware_chips_kbc8042_set_command_response_timing(ibmpc_hardware_chips_kbc8042_device *controller,
    lib_u32 response_ticks)
{
    if (controller == LIB_NULL) return;
    controller->data.command_response_ticks = response_ticks;
}

void ibmpc_hardware_chips_kbc8042_set_command_response_status_polls(ibmpc_hardware_chips_kbc8042_device *controller,
    lib_u8 status_polls)
{
    if (controller == LIB_NULL) return;
    controller->data.command_response_status_polls = status_polls;
}

void ibmpc_hardware_chips_kbc8042_set_serial_delivery_timing(ibmpc_hardware_chips_kbc8042_device *controller,
    lib_u32 delivery_ticks)
{
    if (controller == LIB_NULL) return;
    controller->data.serial_delivery_ticks = delivery_ticks;
    controller->data.serial_delivery_remaining_ticks = 0u;
    ibmpc_hardware_chips_kbc8042_drain_keyboard_serial(controller);
}

void ibmpc_hardware_chips_kbc8042_set_output_pulse_timing(ibmpc_hardware_chips_kbc8042_device *controller,
    lib_u32 pulse_ticks)
{
    if (controller != LIB_NULL) controller->data.output_pulse_ticks = pulse_ticks;
}

lib_status ibmpc_hardware_chips_kbc8042_receive_keyboard_byte(ibmpc_hardware_chips_kbc8042_device *controller,
    lib_u8 native_byte)
{
    return ibmpc_hardware_chips_kbc8042_receive_keyboard_bytes(controller, &native_byte, 1u);
}

lib_status ibmpc_hardware_chips_kbc8042_receive_keyboard_bytes(ibmpc_hardware_chips_kbc8042_device *controller,
    const lib_u8 *native_bytes, lib_size count)
{
    lib_u8 output[IBMPC_HARDWARE_CHIPS_KBC8042_KEYBOARD_SERIAL_CAPACITY];
    lib_size output_count;
    lib_status status;

    if (controller == LIB_NULL || (native_bytes == LIB_NULL && count != 0u)) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    /* Clock inhibition holds the serial buffer, not keyboard scanning.
     * Admit releases now so the keyboard can cancel typematic. */
    if (!ibmpc_hardware_chips_kbc8042_keyboard_unlocked(controller)) return LIB_STATUS_INVALID_STATE;
    status = controller->link.keyboard_admit(controller->link.context,
        native_bytes, count, output, IBMPC_HARDWARE_CHIPS_KBC8042_KEYBOARD_SERIAL_CAPACITY -
        controller->data.keyboard_serial_count, &output_count);
    if (status != LIB_STATUS_OK) return status;
    status = ibmpc_hardware_chips_kbc8042_queue_native_bytes(controller, output, output_count);
    if (status != LIB_STATUS_OK) return status;
    ibmpc_hardware_chips_kbc8042_drain_keyboard_serial(controller);
    return LIB_STATUS_OK;
}

lib_status ibmpc_hardware_chips_kbc8042_receive_aux_packet(ibmpc_hardware_chips_kbc8042_device *controller,
    const lib_u8 packet[3])
{
    lib_u8 index;

    if (controller == LIB_NULL || packet == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (!controller->aux_present || !controller->data.aux_enabled ||
        controller->data.delayed_response_count != 0u ||
        IBMPC_HARDWARE_CHIPS_KBC8042_FIFO_CAPACITY - controller->data.fifo_count < 3u) {
        return LIB_STATUS_INVALID_STATE;
    }
    for (index = 0u; index < 3u; ++index) {
        (void)ibmpc_hardware_chips_kbc8042_enqueue(controller, packet[index],
            IBMPC_HARDWARE_CHIPS_KBC8042_OUTPUT_AUX);
    }
    return LIB_STATUS_OK;
}

lib_status ibmpc_hardware_chips_kbc8042_create(const ibmpc_hardware_chips_kbc8042_link *link, ibmpc_hardware_chips_kbc8042_device **out_controller)
{
    ibmpc_hardware_chips_kbc8042_device *controller;
    if (out_controller == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_controller = LIB_NULL;
    if (link == LIB_NULL || link->keyboard_inputs == LIB_NULL ||
        link->keyboard_start == LIB_NULL || link->keyboard_take_bat == LIB_NULL ||
        link->keyboard_clear_bat == LIB_NULL || link->keyboard_cancel_parameter == LIB_NULL ||
        link->keyboard_write == LIB_NULL || link->aux_write == LIB_NULL ||
        link->keyboard_accepted == LIB_NULL || link->keyboard_admit == LIB_NULL ||
        link->keyboard_advance == LIB_NULL || link->irq == LIB_NULL ||
        link->output_port == LIB_NULL) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    controller = lib_allocate_zero(1u, sizeof(*controller));
    if (controller == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    controller->link = *link;
    controller->aux_present = LIB_TRUE;
    controller->reset_output_port = 1u;
    ibmpc_hardware_chips_kbc8042_reset(controller);
    *out_controller = controller;
    return LIB_STATUS_OK;
}

void ibmpc_hardware_chips_kbc8042_destroy(ibmpc_hardware_chips_kbc8042_device *controller)
{
    if (controller == LIB_NULL) return;
    ibmpc_hardware_chips_kbc8042_deassert_irq1(controller);
    ibmpc_hardware_chips_kbc8042_deassert_irq12(controller);
    lib_release(controller);
}

void ibmpc_hardware_chips_kbc8042_set_aux_present(ibmpc_hardware_chips_kbc8042_device *controller, lib_bool present)
{
    if (controller == LIB_NULL) return;
    controller->aux_present = present;
    if (!present) {
        controller->data.aux_enabled = LIB_FALSE;
        controller->data.command_byte &= ~IBMPC_HARDWARE_CHIPS_KBC8042_COMMAND_IRQ12;
        ibmpc_hardware_chips_kbc8042_deassert_irq12(controller);
    }
    ibmpc_hardware_chips_kbc8042_refresh_current_irq(controller);
}

lib_bool ibmpc_hardware_chips_kbc8042_aux_enabled(const ibmpc_hardware_chips_kbc8042_device *controller)
{
    return controller != LIB_NULL && controller->aux_present && controller->data.aux_enabled;
}
