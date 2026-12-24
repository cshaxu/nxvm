#include "lib/types/test_interface.h"
#include "nxvm-hardware/chips/xtkeyboard/xtkeyboard_interface.h"

typedef struct nxvm_hardware_test_chips_xtkeyboard_receiver {
    lib_u8 bytes[32];
    lib_size count;
    lib_size attempts;
    lib_bool blocked;
} nxvm_hardware_test_chips_xtkeyboard_receiver;

static lib_status nxvm_hardware_test_chips_xtkeyboard_receive(void *context, lib_u8 byte)
{
    nxvm_hardware_test_chips_xtkeyboard_receiver *sink = context;
    ++sink->attempts;
    if (sink->blocked) return LIB_STATUS_INVALID_STATE;
    lib_test_assert(sink->count < sizeof(sink->bytes));
    sink->bytes[sink->count++] = byte;
    return LIB_STATUS_OK;
}

static void nxvm_hardware_test_chips_xtkeyboard_refused_completion(lib_bool bat, lib_bool reset)
{
    const nxvm_hardware_chips_xtkeyboard_timing timing = {12500u, 300000u, 60u, 25u, 0u, 0u};
    nxvm_hardware_test_chips_xtkeyboard_receiver sink = {.blocked = LIB_TRUE};
    nxvm_hardware_chips_xtkeyboard_device *keyboard = LIB_NULL;
    lib_u8 byte = 0x9eu;
    lib_u64 deadline = 0u;
    lib_test_assert(nxvm_hardware_chips_xtkeyboard_create(&timing, nxvm_hardware_test_chips_xtkeyboard_receive, &sink, &keyboard) == LIB_STATUS_OK);
    if (bat) nxvm_hardware_chips_xtkeyboard_advance(keyboard, 12500u);
    nxvm_hardware_chips_xtkeyboard_set_lines(keyboard, LIB_FALSE, LIB_FALSE);
    if (bat) nxvm_hardware_chips_xtkeyboard_advance(keyboard, 300000u);
    else lib_test_assert(nxvm_hardware_chips_xtkeyboard_receive_native_bytes(keyboard, &byte, 1u) == LIB_STATUS_OK);
    lib_test_assert(nxvm_hardware_chips_xtkeyboard_ticks_until_event(keyboard, &deadline) == LIB_STATUS_OK && deadline == 60u);
    nxvm_hardware_chips_xtkeyboard_advance(keyboard, 259u);
    lib_test_assert(sink.attempts == 0u);
    nxvm_hardware_chips_xtkeyboard_advance(keyboard, 1u);
    lib_test_assert(sink.attempts == 1u && sink.count == 0u);
    nxvm_hardware_chips_xtkeyboard_advance(keyboard, 1000000u);
    lib_test_assert(sink.attempts == 1u);
    lib_test_assert(nxvm_hardware_chips_xtkeyboard_ticks_until_event(keyboard, &deadline) == LIB_STATUS_UNSUPPORTED);
    if (reset) nxvm_hardware_chips_xtkeyboard_reset(keyboard);
    sink.blocked = LIB_FALSE;
    nxvm_hardware_chips_xtkeyboard_set_lines(keyboard, LIB_TRUE, LIB_TRUE);
    nxvm_hardware_chips_xtkeyboard_receiver_ready(keyboard);
    lib_test_assert(sink.count == 0u);
    nxvm_hardware_chips_xtkeyboard_set_lines(keyboard, LIB_FALSE, LIB_FALSE);
    lib_test_assert(sink.count == (reset ? 0u : 1u));
    if (!reset) lib_test_assert(sink.bytes[0] == (bat ? 0xaau : byte));
    nxvm_hardware_chips_xtkeyboard_receiver_ready(keyboard);
    nxvm_hardware_chips_xtkeyboard_advance(keyboard, 1000000u);
    lib_test_assert(sink.count == (reset ? 0u : 1u));
    nxvm_hardware_chips_xtkeyboard_destroy(keyboard);
}

static void nxvm_hardware_test_chips_xtkeyboard_inhibited_bat(lib_bool hold_clock)
{
    const nxvm_hardware_chips_xtkeyboard_timing timing = {12500u, 300000u, 60u, 25u, 0u, 0u};
    nxvm_hardware_test_chips_xtkeyboard_receiver sink = {0};
    nxvm_hardware_chips_xtkeyboard_device *keyboard = LIB_NULL;
    lib_u64 deadline = 0u;
    lib_test_assert(nxvm_hardware_chips_xtkeyboard_create(&timing, nxvm_hardware_test_chips_xtkeyboard_receive, &sink, &keyboard) == LIB_STATUS_OK);
    nxvm_hardware_chips_xtkeyboard_advance(keyboard, timing.reset_ticks);
    nxvm_hardware_chips_xtkeyboard_set_lines(keyboard, LIB_FALSE, LIB_FALSE);
    nxvm_hardware_chips_xtkeyboard_set_lines(keyboard, hold_clock, !hold_clock);
    nxvm_hardware_chips_xtkeyboard_advance(keyboard, timing.bat_ticks);
    lib_test_assert(sink.count == 0u);
    lib_test_assert(nxvm_hardware_chips_xtkeyboard_ticks_until_event(keyboard, &deadline) == LIB_STATUS_UNSUPPORTED);
    nxvm_hardware_chips_xtkeyboard_set_lines(keyboard, LIB_FALSE, LIB_FALSE);
    lib_test_assert(nxvm_hardware_chips_xtkeyboard_ticks_until_event(keyboard, &deadline) == LIB_STATUS_OK && deadline == 60u);
    nxvm_hardware_chips_xtkeyboard_advance(keyboard, 260u);
    lib_test_assert(sink.count == 1u && sink.bytes[0] == 0xaau);
    nxvm_hardware_chips_xtkeyboard_destroy(keyboard);
}

static void nxvm_hardware_test_chips_xtkeyboard_line_reset_discards_input(void)
{
    const nxvm_hardware_chips_xtkeyboard_timing timing = {10000u, 30000u, 2u, 1u, 30u, 20u};
    const lib_u8 old_bytes[] = {0x1eu, 0x30u};
    const lib_u8 fresh = 0x2eu;
    for (lib_u8 completed = 0u; completed < 2u; ++completed) {
        for (lib_u8 reset = 0u; reset < 2u; ++reset) {
            nxvm_hardware_test_chips_xtkeyboard_receiver sink = {.blocked = LIB_TRUE};
            nxvm_hardware_chips_xtkeyboard_device *keyboard = LIB_NULL;
            lib_u64 deadline = 0u;
            lib_test_assert(nxvm_hardware_chips_xtkeyboard_create(&timing, nxvm_hardware_test_chips_xtkeyboard_receive, &sink,
                &keyboard) == LIB_STATUS_OK);
            nxvm_hardware_chips_xtkeyboard_set_lines(keyboard, LIB_FALSE, LIB_FALSE);
            lib_test_assert(nxvm_hardware_chips_xtkeyboard_receive_native_bytes(keyboard,
                old_bytes, sizeof(old_bytes)) == LIB_STATUS_OK);
            nxvm_hardware_chips_xtkeyboard_advance(keyboard, completed ? 10u : 1u);
            lib_test_assert(sink.count == 0u);
            nxvm_hardware_chips_xtkeyboard_set_lines(keyboard, LIB_TRUE, LIB_FALSE);
            nxvm_hardware_chips_xtkeyboard_advance(keyboard, timing.reset_ticks - (reset ? 0u : 1u));
            sink.blocked = LIB_FALSE;
            nxvm_hardware_chips_xtkeyboard_set_lines(keyboard, LIB_FALSE, LIB_FALSE);
            if (reset) {
                lib_test_assert(nxvm_hardware_chips_xtkeyboard_ticks_until_event(keyboard,
                    &deadline) == LIB_STATUS_OK && deadline == timing.bat_ticks);
                nxvm_hardware_chips_xtkeyboard_advance(keyboard, timing.bat_ticks + 10u);
                lib_test_assert(sink.count == 1u && sink.bytes[0] == 0xaau);
                nxvm_hardware_chips_xtkeyboard_receiver_ready(keyboard);
                nxvm_hardware_chips_xtkeyboard_advance(keyboard, 100u);
                lib_test_assert(sink.count == 1u);
                lib_test_assert(nxvm_hardware_chips_xtkeyboard_ticks_until_event(keyboard,
                    &deadline) == LIB_STATUS_UNSUPPORTED);
                lib_test_assert(nxvm_hardware_chips_xtkeyboard_receive_native_bytes(keyboard,
                    &fresh, 1u) == LIB_STATUS_OK);
                nxvm_hardware_chips_xtkeyboard_advance(keyboard, 10u);
                lib_test_assert(sink.count == 2u && sink.bytes[1] == fresh);
            } else {
                nxvm_hardware_chips_xtkeyboard_advance(keyboard, 10u);
                nxvm_hardware_chips_xtkeyboard_receiver_ready(keyboard);
                nxvm_hardware_chips_xtkeyboard_advance(keyboard, 10u);
                lib_test_assert(sink.count == 2u && sink.bytes[0] == old_bytes[0] &&
                    sink.bytes[1] == old_bytes[1]);
            }
            nxvm_hardware_chips_xtkeyboard_destroy(keyboard);
        }
    }
}

static void nxvm_hardware_test_chips_xtkeyboard_typematic(void)
{
    const nxvm_hardware_chips_xtkeyboard_timing timing = {10000u, 30000u, 2u, 1u, 30u, 20u};
    nxvm_hardware_test_chips_xtkeyboard_receiver sink = {0};
    nxvm_hardware_chips_xtkeyboard_device *keyboard = LIB_NULL;
    lib_u64 deadline;
    lib_u8 byte;
    lib_test_assert(nxvm_hardware_chips_xtkeyboard_create(&timing, nxvm_hardware_test_chips_xtkeyboard_receive, &sink, &keyboard) == LIB_STATUS_OK);
    for (byte = 1u; byte <= 0x53u; ++byte) {
        lib_u8 released = byte | 0x80u;
        nxvm_hardware_chips_xtkeyboard_reset(keyboard);
        sink = (nxvm_hardware_test_chips_xtkeyboard_receiver){0};
        nxvm_hardware_chips_xtkeyboard_set_lines(keyboard, LIB_FALSE, LIB_FALSE);
        lib_test_assert(nxvm_hardware_chips_xtkeyboard_receive_native_bytes(keyboard, &byte, 1u) == LIB_STATUS_OK);
        nxvm_hardware_chips_xtkeyboard_advance(keyboard, 10u);
        lib_test_assert(sink.count == 1u && sink.bytes[0] == byte);
        lib_test_assert(nxvm_hardware_chips_xtkeyboard_ticks_until_event(keyboard, &deadline) == LIB_STATUS_OK && deadline == 20u);
        nxvm_hardware_chips_xtkeyboard_advance(keyboard, 19u);
        lib_test_assert(sink.count == 1u);
        nxvm_hardware_chips_xtkeyboard_advance(keyboard, 1u);
        lib_test_assert(sink.count == 1u);
        lib_test_assert(nxvm_hardware_chips_xtkeyboard_ticks_until_event(keyboard, &deadline) == LIB_STATUS_OK && deadline == 2u);
        nxvm_hardware_chips_xtkeyboard_advance(keyboard, 10u);
        lib_test_assert(sink.count == 2u && sink.bytes[1] == byte);
        lib_test_assert(nxvm_hardware_chips_xtkeyboard_receive_native_bytes(keyboard, &released, 1u) == LIB_STATUS_OK);
        nxvm_hardware_chips_xtkeyboard_advance(keyboard, 10u);
        lib_test_assert(sink.count == 3u && sink.bytes[2] == released);
        lib_test_assert(nxvm_hardware_chips_xtkeyboard_ticks_until_event(keyboard, &deadline) == LIB_STATUS_UNSUPPORTED);
    }
    for (lib_u8 hold = 0u; hold < 3u; ++hold) {
        nxvm_hardware_chips_xtkeyboard_reset(keyboard);
        sink = (nxvm_hardware_test_chips_xtkeyboard_receiver){.blocked = hold == 2u};
        byte = 0x1eu;
        nxvm_hardware_chips_xtkeyboard_set_lines(keyboard, LIB_FALSE, LIB_FALSE);
        lib_test_assert(nxvm_hardware_chips_xtkeyboard_receive_native_bytes(keyboard, &byte, 1u) == LIB_STATUS_OK);
        nxvm_hardware_chips_xtkeyboard_advance(keyboard, 10u);
        if (hold != 2u) nxvm_hardware_chips_xtkeyboard_set_lines(keyboard, hold == 0u, hold == 1u);
        nxvm_hardware_chips_xtkeyboard_advance(keyboard, 500u);
        lib_test_assert(sink.count == (hold == 2u ? 0u : 1u));
        lib_test_assert(nxvm_hardware_chips_xtkeyboard_ticks_until_event(keyboard, &deadline) == LIB_STATUS_UNSUPPORTED);
        sink.blocked = LIB_FALSE;
        nxvm_hardware_chips_xtkeyboard_set_lines(keyboard, LIB_FALSE, LIB_FALSE);
        nxvm_hardware_chips_xtkeyboard_receiver_ready(keyboard);
        lib_test_assert(sink.count == 1u);
        lib_test_assert(nxvm_hardware_chips_xtkeyboard_ticks_until_event(keyboard, &deadline) == LIB_STATUS_OK && deadline == 20u);
        nxvm_hardware_chips_xtkeyboard_advance(keyboard, 30u);
        lib_test_assert(sink.count == 2u && sink.bytes[1] == byte);
    }
    nxvm_hardware_chips_xtkeyboard_reset(keyboard);
    sink = (nxvm_hardware_test_chips_xtkeyboard_receiver){0};
    nxvm_hardware_chips_xtkeyboard_set_lines(keyboard, LIB_FALSE, LIB_FALSE);
    byte = 0x1eu;
    lib_test_assert(nxvm_hardware_chips_xtkeyboard_receive_native_bytes(keyboard, &byte, 1u) == LIB_STATUS_OK);
    nxvm_hardware_chips_xtkeyboard_advance(keyboard, 10u);
    byte = 0x30u;
    lib_test_assert(nxvm_hardware_chips_xtkeyboard_receive_native_bytes(keyboard, &byte, 1u) == LIB_STATUS_OK);
    nxvm_hardware_chips_xtkeyboard_advance(keyboard, 10u);
    byte = 0x9eu;
    lib_test_assert(nxvm_hardware_chips_xtkeyboard_receive_native_bytes(keyboard, &byte, 1u) == LIB_STATUS_OK);
    nxvm_hardware_chips_xtkeyboard_advance(keyboard, 10u);
    lib_test_assert(nxvm_hardware_chips_xtkeyboard_ticks_until_event(keyboard, &deadline) == LIB_STATUS_OK && deadline == 10u);
    nxvm_hardware_chips_xtkeyboard_advance(keyboard, 20u);
    lib_test_assert(sink.count == 4u && sink.bytes[3] == 0x30u);
    nxvm_hardware_chips_xtkeyboard_reset(keyboard);
    lib_test_assert(nxvm_hardware_chips_xtkeyboard_ticks_until_event(keyboard, &deadline) == LIB_STATUS_UNSUPPORTED);
    nxvm_hardware_chips_xtkeyboard_destroy(keyboard);
    {
        nxvm_hardware_chips_xtkeyboard_timing invalid = timing;
        invalid.repeat_period_ticks = 0u;
        lib_test_assert(nxvm_hardware_chips_xtkeyboard_create(&invalid, nxvm_hardware_test_chips_xtkeyboard_receive, &sink, &keyboard) == LIB_STATUS_INVALID_ARGUMENT);
        lib_test_assert(keyboard == LIB_NULL);
        invalid = (nxvm_hardware_chips_xtkeyboard_timing){0u, 0u, 0u, 0u, 30u, 20u};
        lib_test_assert(nxvm_hardware_chips_xtkeyboard_create(&invalid, nxvm_hardware_test_chips_xtkeyboard_receive, &sink, &keyboard) == LIB_STATUS_INVALID_ARGUMENT);
        lib_test_assert(keyboard == LIB_NULL);
    }
}

int main(void)
{
    const nxvm_hardware_chips_xtkeyboard_timing timing = {12500u, 300000u, 60u, 25u, 0u, 0u};
    const nxvm_hardware_chips_xtkeyboard_timing disabled = {0u, 0u, 0u, 0u, 0u, 0u};
    const nxvm_hardware_chips_xtkeyboard_timing invalid = {1u, 0u, 1u, 1u, 0u, 0u};
    nxvm_hardware_test_chips_xtkeyboard_receiver sink = {0};
    nxvm_hardware_chips_xtkeyboard_device *keyboard = LIB_NULL;
    lib_u8 bytes[17];
    lib_u64 deadline = 0u;
    lib_test_assert(nxvm_hardware_chips_xtkeyboard_create(&invalid, nxvm_hardware_test_chips_xtkeyboard_receive, &sink, &keyboard) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(keyboard == LIB_NULL);
    lib_test_assert(nxvm_hardware_chips_xtkeyboard_create(&timing, LIB_NULL, &sink, &keyboard) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(nxvm_hardware_chips_xtkeyboard_create(&timing, nxvm_hardware_test_chips_xtkeyboard_receive, &sink, &keyboard) == LIB_STATUS_OK);
    for (lib_size index = 0u; index < sizeof(bytes); ++index) bytes[index] = (lib_u8)(0x10u + index);
    nxvm_hardware_chips_xtkeyboard_set_lines(keyboard, LIB_FALSE, LIB_FALSE);
    lib_test_assert(nxvm_hardware_chips_xtkeyboard_receive_native_bytes(keyboard, bytes, 1u) == LIB_STATUS_OK);
    nxvm_hardware_chips_xtkeyboard_advance(keyboard, 10u);
    nxvm_hardware_chips_xtkeyboard_set_lines(keyboard, LIB_TRUE, LIB_FALSE);
    nxvm_hardware_chips_xtkeyboard_advance(keyboard, 100u);
    lib_test_assert(sink.count == 0u);
    lib_test_assert(nxvm_hardware_chips_xtkeyboard_ticks_until_event(keyboard, &deadline) == LIB_STATUS_UNSUPPORTED);
    nxvm_hardware_chips_xtkeyboard_set_lines(keyboard, LIB_FALSE, LIB_FALSE);
    lib_test_assert(nxvm_hardware_chips_xtkeyboard_ticks_until_event(keyboard, &deadline) == LIB_STATUS_OK && deadline == 50u);
    nxvm_hardware_chips_xtkeyboard_advance(keyboard, 250u);
    lib_test_assert(sink.count == 1u && sink.bytes[0] == bytes[0]);
    nxvm_hardware_chips_xtkeyboard_reset(keyboard);
    sink = (nxvm_hardware_test_chips_xtkeyboard_receiver){0};
    lib_test_assert(nxvm_hardware_chips_xtkeyboard_receive_native_bytes(keyboard, bytes, 16u) == LIB_STATUS_OK);
    lib_test_assert(nxvm_hardware_chips_xtkeyboard_receive_native_bytes(keyboard, bytes + 16u, 1u) == LIB_STATUS_OK);
    nxvm_hardware_chips_xtkeyboard_set_lines(keyboard, LIB_FALSE, LIB_FALSE);
    for (lib_size index = 0u; index < 16u; ++index) {
        nxvm_hardware_chips_xtkeyboard_advance(keyboard, 260u);
        lib_test_assert(sink.count == index + 1u);
        lib_test_assert(sink.bytes[index] == (index == 15u ? 0xffu : bytes[index]));
        nxvm_hardware_chips_xtkeyboard_receiver_ready(keyboard);
    }
    lib_test_assert(nxvm_hardware_chips_xtkeyboard_ticks_until_event(keyboard, &deadline) == LIB_STATUS_UNSUPPORTED);
    nxvm_hardware_chips_xtkeyboard_reset(keyboard);
    sink = (nxvm_hardware_test_chips_xtkeyboard_receiver){0};
    lib_test_assert(nxvm_hardware_chips_xtkeyboard_receive_native_bytes(keyboard, bytes, 17u) == LIB_STATUS_OK);
    nxvm_hardware_chips_xtkeyboard_set_lines(keyboard, LIB_FALSE, LIB_FALSE);
    nxvm_hardware_chips_xtkeyboard_advance(keyboard, 260u);
    lib_test_assert(sink.count == 1u && sink.bytes[0] == 0xffu);
    nxvm_hardware_chips_xtkeyboard_destroy(keyboard);
    lib_test_assert(nxvm_hardware_chips_xtkeyboard_create(&disabled, nxvm_hardware_test_chips_xtkeyboard_receive, &sink, &keyboard) == LIB_STATUS_OK);
    nxvm_hardware_chips_xtkeyboard_advance(keyboard, LIB_UINT64_MAX);
    nxvm_hardware_chips_xtkeyboard_set_lines(keyboard, LIB_FALSE, LIB_FALSE);
    lib_test_assert(nxvm_hardware_chips_xtkeyboard_receive_native_bytes(keyboard, bytes, 1u) == LIB_STATUS_OK);
    lib_test_assert(nxvm_hardware_chips_xtkeyboard_ticks_until_event(keyboard, &deadline) == LIB_STATUS_UNSUPPORTED);
    nxvm_hardware_chips_xtkeyboard_destroy(keyboard);
    nxvm_hardware_test_chips_xtkeyboard_refused_completion(LIB_FALSE, LIB_FALSE);
    nxvm_hardware_test_chips_xtkeyboard_refused_completion(LIB_TRUE, LIB_FALSE);
    nxvm_hardware_test_chips_xtkeyboard_refused_completion(LIB_FALSE, LIB_TRUE);
    nxvm_hardware_test_chips_xtkeyboard_refused_completion(LIB_TRUE, LIB_TRUE);
    nxvm_hardware_test_chips_xtkeyboard_inhibited_bat(LIB_TRUE);
    nxvm_hardware_test_chips_xtkeyboard_inhibited_bat(LIB_FALSE);
    nxvm_hardware_test_chips_xtkeyboard_line_reset_discards_input();
    nxvm_hardware_test_chips_xtkeyboard_typematic();
    return 0;
}
