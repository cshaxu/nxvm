/* Copyright 2012-2026 Neko. */
#include "lib/types/memory_interface.h"
#include "ibmpc-hardware/chips/xtkeyboard/xtkeyboard_interface.h"

#define IBMPC_HARDWARE_CHIPS_XTKEYBOARD_FIFO_CAPACITY 16u

struct ibmpc_hardware_chips_xtkeyboard_device {
    ibmpc_hardware_chips_xtkeyboard_timing timing;
    ibmpc_hardware_chips_xtkeyboard_receive receive;
    void *context;
    lib_u64 serial_remaining_ticks;
    lib_u64 bat_remaining_ticks;
    lib_u64 clock_low_ticks;
    lib_u64 repeat_remaining_ticks;
    lib_u8 fifo[IBMPC_HARDWARE_CHIPS_XTKEYBOARD_FIFO_CAPACITY];
    lib_u8 fifo_head, fifo_count, serial_byte, serial_bits_remaining;
    lib_bool clock_held, clear_asserted, serial_active, serial_response;
    lib_bool bat_active, bat_result_pending;
    lib_u8 repeat_byte;
};

static lib_bool ibmpc_hardware_chips_xtkeyboard_repeat_enabled(const ibmpc_hardware_chips_xtkeyboard_device *keyboard)
{
    return keyboard->repeat_byte != 0u && keyboard->timing.repeat_delay_ticks != 0u &&
        !keyboard->clock_held && !keyboard->clear_asserted &&
        !keyboard->bat_active && !keyboard->bat_result_pending &&
        keyboard->fifo_count < IBMPC_HARDWARE_CHIPS_XTKEYBOARD_FIFO_CAPACITY &&
        !(keyboard->serial_active && keyboard->serial_bits_remaining == 0u);
}

static void ibmpc_hardware_chips_xtkeyboard_finish_serial(ibmpc_hardware_chips_xtkeyboard_device *keyboard)
{
    if (keyboard == LIB_NULL || !keyboard->serial_active) return;
    keyboard->serial_remaining_ticks = 0u;
    if (keyboard->receive(keyboard->context,
            keyboard->serial_byte) != LIB_STATUS_OK) return;
    if (!keyboard->serial_response) {
        keyboard->fifo_head = (lib_u8)((keyboard->fifo_head + 1u) %
            IBMPC_HARDWARE_CHIPS_XTKEYBOARD_FIFO_CAPACITY);
        --keyboard->fifo_count;
    }
    keyboard->serial_active = LIB_FALSE;
    keyboard->serial_response = LIB_FALSE;
    keyboard->serial_remaining_ticks = 0u;
}

static void ibmpc_hardware_chips_xtkeyboard_start_serial(ibmpc_hardware_chips_xtkeyboard_device *keyboard)
{
    if (keyboard == LIB_NULL || keyboard->bat_active || keyboard->clock_held ||
        keyboard->clear_asserted || keyboard->timing.first_edge_ticks == 0u) return;
    if (keyboard->serial_active) {
        /* A completed frame waits for receiver release, not more bit clocks. */
        if (keyboard->serial_bits_remaining == 0u) {
            ibmpc_hardware_chips_xtkeyboard_finish_serial(keyboard);
        }
        return;
    }
    if (!keyboard->bat_result_pending && keyboard->fifo_count == 0u) return;
    keyboard->serial_response = keyboard->bat_result_pending;
    keyboard->serial_byte = keyboard->bat_result_pending ? 0xaau : keyboard->fifo[keyboard->fifo_head];
    keyboard->bat_result_pending = LIB_FALSE;
    keyboard->serial_bits_remaining = 9u;
    keyboard->serial_remaining_ticks = keyboard->timing.first_edge_ticks;
    keyboard->serial_active = LIB_TRUE;
}

lib_status ibmpc_hardware_chips_xtkeyboard_create(const ibmpc_hardware_chips_xtkeyboard_timing *timing,
    ibmpc_hardware_chips_xtkeyboard_receive receive, void *context, ibmpc_hardware_chips_xtkeyboard_device **out_keyboard)
{
    ibmpc_hardware_chips_xtkeyboard_device *keyboard;
    lib_bool disabled;

    if (out_keyboard == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_keyboard = LIB_NULL;
    if (timing == LIB_NULL || receive == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    disabled = timing->reset_ticks == 0u && timing->bat_ticks == 0u &&
        timing->first_edge_ticks == 0u && timing->clock_ticks == 0u;
    if (!disabled && (timing->reset_ticks == 0u || timing->bat_ticks == 0u ||
        timing->first_edge_ticks == 0u || timing->clock_ticks == 0u)) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    if ((timing->repeat_delay_ticks == 0u) != (timing->repeat_period_ticks == 0u) ||
        (disabled && timing->repeat_delay_ticks != 0u)) return LIB_STATUS_INVALID_ARGUMENT;
    keyboard = lib_allocate_zero(1u, sizeof(*keyboard));
    if (keyboard == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    keyboard->timing = *timing;
    keyboard->receive = receive;
    keyboard->context = context;
    ibmpc_hardware_chips_xtkeyboard_reset(keyboard);
    *out_keyboard = keyboard;
    return LIB_STATUS_OK;
}

void ibmpc_hardware_chips_xtkeyboard_reset(ibmpc_hardware_chips_xtkeyboard_device *keyboard)
{
    if (keyboard == LIB_NULL) return;
    keyboard->serial_remaining_ticks = 0u;
    keyboard->bat_remaining_ticks = 0u;
    keyboard->clock_low_ticks = 0u;
    keyboard->repeat_remaining_ticks = 0u;
    keyboard->repeat_byte = 0u;
    keyboard->fifo_head = 0u;
    keyboard->fifo_count = 0u;
    keyboard->serial_byte = 0u;
    keyboard->serial_bits_remaining = 0u;
    keyboard->clock_held = LIB_TRUE;
    keyboard->clear_asserted = LIB_FALSE;
    keyboard->serial_active = LIB_FALSE;
    keyboard->serial_response = LIB_FALSE;
    keyboard->bat_active = LIB_FALSE;
    keyboard->bat_result_pending = LIB_FALSE;
}

void ibmpc_hardware_chips_xtkeyboard_destroy(ibmpc_hardware_chips_xtkeyboard_device *keyboard)
{
    lib_release(keyboard);
}

void ibmpc_hardware_chips_xtkeyboard_set_lines(ibmpc_hardware_chips_xtkeyboard_device *keyboard,
    lib_bool clock_held, lib_bool clear_asserted)
{
    if (keyboard == LIB_NULL) return;
    if (keyboard->clock_held && !clock_held) {
        if (keyboard->timing.reset_ticks != 0u &&
            keyboard->clock_low_ticks >= keyboard->timing.reset_ticks) {
            ibmpc_hardware_chips_xtkeyboard_reset(keyboard);
            keyboard->bat_active = LIB_TRUE;
            keyboard->bat_remaining_ticks = keyboard->timing.bat_ticks;
        }
        keyboard->clock_low_ticks = 0u;
    }
    keyboard->clock_held = clock_held;
    keyboard->clear_asserted = clear_asserted;
    if (!clock_held && !clear_asserted) ibmpc_hardware_chips_xtkeyboard_start_serial(keyboard);
}

void ibmpc_hardware_chips_xtkeyboard_receiver_ready(ibmpc_hardware_chips_xtkeyboard_device *keyboard)
{
    ibmpc_hardware_chips_xtkeyboard_start_serial(keyboard);
}

lib_status ibmpc_hardware_chips_xtkeyboard_receive_native_bytes(ibmpc_hardware_chips_xtkeyboard_device *keyboard,
    const lib_u8 *bytes, lib_size count)
{
    lib_size index;
    lib_u8 tail;

    if (keyboard == LIB_NULL || (bytes == LIB_NULL && count != 0u)) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    /* The selected 83-key model retains last-slot FF on overflow. The source
     * proves sixteen-code capacity, not this exact overflow-slot policy. */
    if (count > IBMPC_HARDWARE_CHIPS_XTKEYBOARD_FIFO_CAPACITY - keyboard->fifo_count) {
        tail = (lib_u8)((keyboard->fifo_head + keyboard->fifo_count - 1u) %
            IBMPC_HARDWARE_CHIPS_XTKEYBOARD_FIFO_CAPACITY);
        if (keyboard->fifo_count < IBMPC_HARDWARE_CHIPS_XTKEYBOARD_FIFO_CAPACITY) {
            tail = (lib_u8)((keyboard->fifo_head + keyboard->fifo_count) %
                IBMPC_HARDWARE_CHIPS_XTKEYBOARD_FIFO_CAPACITY);
            ++keyboard->fifo_count;
        }
        keyboard->fifo[tail] = 0xffu;
        ibmpc_hardware_chips_xtkeyboard_start_serial(keyboard);
        return LIB_STATUS_OK;
    }
    for (index = 0u; index < count; ++index) {
        lib_u8 tail = (lib_u8)((keyboard->fifo_head +
            keyboard->fifo_count) % IBMPC_HARDWARE_CHIPS_XTKEYBOARD_FIFO_CAPACITY);
        keyboard->fifo[tail] = bytes[index];
        ++keyboard->fifo_count;
    }
    /* The selected 83-key endpoint uses one-byte set-1 make/break codes.
     * Extended input remains transportable, but is not a qualified XT key. */
    if (count == 1u) {
        if (bytes[0] != 0u && bytes[0] < 0x80u) {
            keyboard->repeat_byte = bytes[0];
            keyboard->repeat_remaining_ticks = keyboard->timing.repeat_delay_ticks;
        } else if ((bytes[0] & 0x7fu) == keyboard->repeat_byte) {
            keyboard->repeat_byte = 0u;
            keyboard->repeat_remaining_ticks = 0u;
        }
    }
    ibmpc_hardware_chips_xtkeyboard_start_serial(keyboard);
    return LIB_STATUS_OK;
}

void ibmpc_hardware_chips_xtkeyboard_advance(ibmpc_hardware_chips_xtkeyboard_device *keyboard,
    lib_u64 ticks)
{
    if (keyboard == LIB_NULL || ticks == 0u) return;
    if (keyboard->clock_held && !keyboard->bat_active) {
        keyboard->clock_low_ticks = LIB_UINT64_MAX - keyboard->clock_low_ticks < ticks ?
            LIB_UINT64_MAX : keyboard->clock_low_ticks + ticks;
        return;
    }
    while (ticks != 0u) {
        lib_u64 step;
        lib_bool repeating;
        if (keyboard->clear_asserted && !keyboard->bat_active) return;
        if (keyboard->bat_active) {
            if (ticks < keyboard->bat_remaining_ticks) {
                keyboard->bat_remaining_ticks -= ticks;
                return;
            }
            ticks -= keyboard->bat_remaining_ticks;
            keyboard->bat_active = LIB_FALSE;
            keyboard->bat_remaining_ticks = 0u;
            keyboard->bat_result_pending = LIB_TRUE;
        }
        if (keyboard->bat_result_pending) ibmpc_hardware_chips_xtkeyboard_start_serial(keyboard);
        if (keyboard->serial_active && keyboard->serial_bits_remaining == 0u) return;
        repeating = ibmpc_hardware_chips_xtkeyboard_repeat_enabled(keyboard);
        if (!keyboard->serial_active && !repeating) return;
        step = ticks;
        if (keyboard->serial_active && step > keyboard->serial_remaining_ticks) {
            step = keyboard->serial_remaining_ticks;
        }
        if (repeating && step > keyboard->repeat_remaining_ticks) {
            step = keyboard->repeat_remaining_ticks;
        }
        ticks -= step;
        if (repeating) keyboard->repeat_remaining_ticks -= step;
        if (keyboard->serial_active) {
            keyboard->serial_remaining_ticks -= step;
            if (keyboard->serial_remaining_ticks == 0u) {
                if (--keyboard->serial_bits_remaining == 0u) {
                    ibmpc_hardware_chips_xtkeyboard_finish_serial(keyboard);
                } else keyboard->serial_remaining_ticks = keyboard->timing.clock_ticks;
            }
        }
        if (repeating && keyboard->repeat_remaining_ticks == 0u) {
            if (ibmpc_hardware_chips_xtkeyboard_repeat_enabled(keyboard)) {
                /* Capacity was checked above; this uses the ordinary FIFO. */
                (void)ibmpc_hardware_chips_xtkeyboard_receive_native_bytes(keyboard,
                    &keyboard->repeat_byte, 1u);
            }
            keyboard->repeat_remaining_ticks = keyboard->timing.repeat_period_ticks;
        }
    }
}

lib_status ibmpc_hardware_chips_xtkeyboard_ticks_until_event(const ibmpc_hardware_chips_xtkeyboard_device *keyboard,
    lib_u64 *out_ticks)
{
    if (keyboard == LIB_NULL || out_ticks == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (keyboard->bat_active) *out_ticks = keyboard->bat_remaining_ticks;
    else if (keyboard->serial_active && !keyboard->clock_held && !keyboard->clear_asserted) {
        *out_ticks = keyboard->serial_remaining_ticks;
    }
    else if (ibmpc_hardware_chips_xtkeyboard_repeat_enabled(keyboard)) {
        *out_ticks = keyboard->repeat_remaining_ticks;
    } else return LIB_STATUS_UNSUPPORTED;
    if (ibmpc_hardware_chips_xtkeyboard_repeat_enabled(keyboard) &&
        keyboard->repeat_remaining_ticks < *out_ticks) {
        *out_ticks = keyboard->repeat_remaining_ticks;
    }
    return *out_ticks == 0u ? LIB_STATUS_UNSUPPORTED : LIB_STATUS_OK;
}
