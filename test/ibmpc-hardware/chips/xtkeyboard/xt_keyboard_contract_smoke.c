#include "lib/types/test_interface.h"
#include "ibmpc-hardware/chips/xtkeyboard/xtkeyboard_interface.h"

typedef struct ibmpc_hardware_test_chips_xtkeyboard_receiver {
    lib_u8 bytes[32];
    lib_size count;
    lib_size attempts;
    lib_bool blocked;
} ibmpc_hardware_test_chips_xtkeyboard_receiver;

static lib_status ibmpc_hardware_test_chips_xtkeyboard_receive(void *context, lib_u8 byte)
{
    ibmpc_hardware_test_chips_xtkeyboard_receiver *sink = context;
    ++sink->attempts;
    if (sink->blocked) return LIB_STATUS_INVALID_STATE;
    lib_test_assert(sink->count < sizeof(sink->bytes));
    sink->bytes[sink->count++] = byte;
    return LIB_STATUS_OK;
}

static void ibmpc_hardware_test_chips_xtkeyboard_refused_completion(lib_bool bat, lib_bool reset)
{
    const ibmpc_hardware_chips_xtkeyboard_timing timing = {12500u, 300000u, 60u, 25u, 0u, 0u};
    ibmpc_hardware_test_chips_xtkeyboard_receiver sink = {.blocked = LIB_TRUE};
    ibmpc_hardware_chips_xtkeyboard_device *keyboard = LIB_NULL;
    lib_u8 byte = 0x9eu;
    lib_u64 deadline = 0u;
    lib_test_assert(ibmpc_hardware_chips_xtkeyboard_create(&timing, ibmpc_hardware_test_chips_xtkeyboard_receive, &sink, &keyboard) == LIB_STATUS_OK);
    if (bat) ibmpc_hardware_chips_xtkeyboard_advance(keyboard, 12500u);
    ibmpc_hardware_chips_xtkeyboard_set_lines(keyboard, LIB_FALSE, LIB_FALSE);
    if (bat) ibmpc_hardware_chips_xtkeyboard_advance(keyboard, 300000u);
    else lib_test_assert(ibmpc_hardware_chips_xtkeyboard_receive_native_bytes(keyboard, &byte, 1u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_chips_xtkeyboard_ticks_until_event(keyboard, &deadline) == LIB_STATUS_OK && deadline == 60u);
    ibmpc_hardware_chips_xtkeyboard_advance(keyboard, 259u);
    lib_test_assert(sink.attempts == 0u);
    ibmpc_hardware_chips_xtkeyboard_advance(keyboard, 1u);
    lib_test_assert(sink.attempts == 1u && sink.count == 0u);
    ibmpc_hardware_chips_xtkeyboard_advance(keyboard, 1000000u);
    lib_test_assert(sink.attempts == 1u);
    lib_test_assert(ibmpc_hardware_chips_xtkeyboard_ticks_until_event(keyboard, &deadline) == LIB_STATUS_UNSUPPORTED);
    if (reset) ibmpc_hardware_chips_xtkeyboard_reset(keyboard);
    sink.blocked = LIB_FALSE;
    ibmpc_hardware_chips_xtkeyboard_set_lines(keyboard, LIB_TRUE, LIB_TRUE);
    ibmpc_hardware_chips_xtkeyboard_receiver_ready(keyboard);
    lib_test_assert(sink.count == 0u);
    ibmpc_hardware_chips_xtkeyboard_set_lines(keyboard, LIB_FALSE, LIB_FALSE);
    lib_test_assert(sink.count == (reset ? 0u : 1u));
    if (!reset) lib_test_assert(sink.bytes[0] == (bat ? 0xaau : byte));
    ibmpc_hardware_chips_xtkeyboard_receiver_ready(keyboard);
    ibmpc_hardware_chips_xtkeyboard_advance(keyboard, 1000000u);
    lib_test_assert(sink.count == (reset ? 0u : 1u));
    ibmpc_hardware_chips_xtkeyboard_destroy(keyboard);
}

static void ibmpc_hardware_test_chips_xtkeyboard_inhibited_bat(lib_bool hold_clock)
{
    const ibmpc_hardware_chips_xtkeyboard_timing timing = {12500u, 300000u, 60u, 25u, 0u, 0u};
    ibmpc_hardware_test_chips_xtkeyboard_receiver sink = {0};
    ibmpc_hardware_chips_xtkeyboard_device *keyboard = LIB_NULL;
    lib_u64 deadline = 0u;
    lib_test_assert(ibmpc_hardware_chips_xtkeyboard_create(&timing, ibmpc_hardware_test_chips_xtkeyboard_receive, &sink, &keyboard) == LIB_STATUS_OK);
    ibmpc_hardware_chips_xtkeyboard_advance(keyboard, timing.reset_ticks);
    ibmpc_hardware_chips_xtkeyboard_set_lines(keyboard, LIB_FALSE, LIB_FALSE);
    ibmpc_hardware_chips_xtkeyboard_set_lines(keyboard, hold_clock, !hold_clock);
    ibmpc_hardware_chips_xtkeyboard_advance(keyboard, timing.bat_ticks);
    lib_test_assert(sink.count == 0u);
    lib_test_assert(ibmpc_hardware_chips_xtkeyboard_ticks_until_event(keyboard, &deadline) == LIB_STATUS_UNSUPPORTED);
    ibmpc_hardware_chips_xtkeyboard_set_lines(keyboard, LIB_FALSE, LIB_FALSE);
    lib_test_assert(ibmpc_hardware_chips_xtkeyboard_ticks_until_event(keyboard, &deadline) == LIB_STATUS_OK && deadline == 60u);
    ibmpc_hardware_chips_xtkeyboard_advance(keyboard, 260u);
    lib_test_assert(sink.count == 1u && sink.bytes[0] == 0xaau);
    ibmpc_hardware_chips_xtkeyboard_destroy(keyboard);
}

static void ibmpc_hardware_test_chips_xtkeyboard_line_reset_discards_input(void)
{
    const ibmpc_hardware_chips_xtkeyboard_timing timing = {10000u, 30000u, 2u, 1u, 30u, 20u};
    const lib_u8 old_bytes[] = {0x1eu, 0x30u};
    const lib_u8 fresh = 0x2eu;
    for (lib_u8 completed = 0u; completed < 2u; ++completed) {
        for (lib_u8 reset = 0u; reset < 2u; ++reset) {
            ibmpc_hardware_test_chips_xtkeyboard_receiver sink = {.blocked = LIB_TRUE};
            ibmpc_hardware_chips_xtkeyboard_device *keyboard = LIB_NULL;
            lib_u64 deadline = 0u;
            lib_test_assert(ibmpc_hardware_chips_xtkeyboard_create(&timing, ibmpc_hardware_test_chips_xtkeyboard_receive, &sink,
                &keyboard) == LIB_STATUS_OK);
            ibmpc_hardware_chips_xtkeyboard_set_lines(keyboard, LIB_FALSE, LIB_FALSE);
            lib_test_assert(ibmpc_hardware_chips_xtkeyboard_receive_native_bytes(keyboard,
                old_bytes, sizeof(old_bytes)) == LIB_STATUS_OK);
            ibmpc_hardware_chips_xtkeyboard_advance(keyboard, completed ? 10u : 1u);
            lib_test_assert(sink.count == 0u);
            ibmpc_hardware_chips_xtkeyboard_set_lines(keyboard, LIB_TRUE, LIB_FALSE);
            ibmpc_hardware_chips_xtkeyboard_advance(keyboard, timing.reset_ticks - (reset ? 0u : 1u));
            sink.blocked = LIB_FALSE;
            ibmpc_hardware_chips_xtkeyboard_set_lines(keyboard, LIB_FALSE, LIB_FALSE);
            if (reset) {
                lib_test_assert(ibmpc_hardware_chips_xtkeyboard_ticks_until_event(keyboard,
                    &deadline) == LIB_STATUS_OK && deadline == timing.bat_ticks);
                ibmpc_hardware_chips_xtkeyboard_advance(keyboard, timing.bat_ticks + 10u);
                lib_test_assert(sink.count == 1u && sink.bytes[0] == 0xaau);
                ibmpc_hardware_chips_xtkeyboard_receiver_ready(keyboard);
                ibmpc_hardware_chips_xtkeyboard_advance(keyboard, 100u);
                lib_test_assert(sink.count == 1u);
                lib_test_assert(ibmpc_hardware_chips_xtkeyboard_ticks_until_event(keyboard,
                    &deadline) == LIB_STATUS_UNSUPPORTED);
                lib_test_assert(ibmpc_hardware_chips_xtkeyboard_receive_native_bytes(keyboard,
                    &fresh, 1u) == LIB_STATUS_OK);
                ibmpc_hardware_chips_xtkeyboard_advance(keyboard, 10u);
                lib_test_assert(sink.count == 2u && sink.bytes[1] == fresh);
            } else {
                ibmpc_hardware_chips_xtkeyboard_advance(keyboard, 10u);
                ibmpc_hardware_chips_xtkeyboard_receiver_ready(keyboard);
                ibmpc_hardware_chips_xtkeyboard_advance(keyboard, 10u);
                lib_test_assert(sink.count == 2u && sink.bytes[0] == old_bytes[0] &&
                    sink.bytes[1] == old_bytes[1]);
            }
            ibmpc_hardware_chips_xtkeyboard_destroy(keyboard);
        }
    }
}

static void ibmpc_hardware_test_chips_xtkeyboard_typematic(void)
{
    const ibmpc_hardware_chips_xtkeyboard_timing timing = {10000u, 30000u, 2u, 1u, 30u, 20u};
    ibmpc_hardware_test_chips_xtkeyboard_receiver sink = {0};
    ibmpc_hardware_chips_xtkeyboard_device *keyboard = LIB_NULL;
    lib_u64 deadline;
    lib_u8 byte;
    lib_test_assert(ibmpc_hardware_chips_xtkeyboard_create(&timing, ibmpc_hardware_test_chips_xtkeyboard_receive, &sink, &keyboard) == LIB_STATUS_OK);
    for (byte = 1u; byte <= 0x53u; ++byte) {
        lib_u8 released = byte | 0x80u;
        ibmpc_hardware_chips_xtkeyboard_reset(keyboard);
        sink = (ibmpc_hardware_test_chips_xtkeyboard_receiver){0};
        ibmpc_hardware_chips_xtkeyboard_set_lines(keyboard, LIB_FALSE, LIB_FALSE);
        lib_test_assert(ibmpc_hardware_chips_xtkeyboard_receive_native_bytes(keyboard, &byte, 1u) == LIB_STATUS_OK);
        ibmpc_hardware_chips_xtkeyboard_advance(keyboard, 10u);
        lib_test_assert(sink.count == 1u && sink.bytes[0] == byte);
        lib_test_assert(ibmpc_hardware_chips_xtkeyboard_ticks_until_event(keyboard, &deadline) == LIB_STATUS_OK && deadline == 20u);
        ibmpc_hardware_chips_xtkeyboard_advance(keyboard, 19u);
        lib_test_assert(sink.count == 1u);
        ibmpc_hardware_chips_xtkeyboard_advance(keyboard, 1u);
        lib_test_assert(sink.count == 1u);
        lib_test_assert(ibmpc_hardware_chips_xtkeyboard_ticks_until_event(keyboard, &deadline) == LIB_STATUS_OK && deadline == 2u);
        ibmpc_hardware_chips_xtkeyboard_advance(keyboard, 10u);
        lib_test_assert(sink.count == 2u && sink.bytes[1] == byte);
        lib_test_assert(ibmpc_hardware_chips_xtkeyboard_receive_native_bytes(keyboard, &released, 1u) == LIB_STATUS_OK);
        ibmpc_hardware_chips_xtkeyboard_advance(keyboard, 10u);
        lib_test_assert(sink.count == 3u && sink.bytes[2] == released);
        lib_test_assert(ibmpc_hardware_chips_xtkeyboard_ticks_until_event(keyboard, &deadline) == LIB_STATUS_UNSUPPORTED);
    }
    for (lib_u8 hold = 0u; hold < 3u; ++hold) {
        ibmpc_hardware_chips_xtkeyboard_reset(keyboard);
        sink = (ibmpc_hardware_test_chips_xtkeyboard_receiver){.blocked = hold == 2u};
        byte = 0x1eu;
        ibmpc_hardware_chips_xtkeyboard_set_lines(keyboard, LIB_FALSE, LIB_FALSE);
        lib_test_assert(ibmpc_hardware_chips_xtkeyboard_receive_native_bytes(keyboard, &byte, 1u) == LIB_STATUS_OK);
        ibmpc_hardware_chips_xtkeyboard_advance(keyboard, 10u);
        if (hold != 2u) ibmpc_hardware_chips_xtkeyboard_set_lines(keyboard, hold == 0u, hold == 1u);
        ibmpc_hardware_chips_xtkeyboard_advance(keyboard, 500u);
        lib_test_assert(sink.count == (hold == 2u ? 0u : 1u));
        lib_test_assert(ibmpc_hardware_chips_xtkeyboard_ticks_until_event(keyboard, &deadline) == LIB_STATUS_UNSUPPORTED);
        sink.blocked = LIB_FALSE;
        ibmpc_hardware_chips_xtkeyboard_set_lines(keyboard, LIB_FALSE, LIB_FALSE);
        ibmpc_hardware_chips_xtkeyboard_receiver_ready(keyboard);
        lib_test_assert(sink.count == 1u);
        lib_test_assert(ibmpc_hardware_chips_xtkeyboard_ticks_until_event(keyboard, &deadline) == LIB_STATUS_OK && deadline == 20u);
        ibmpc_hardware_chips_xtkeyboard_advance(keyboard, 30u);
        lib_test_assert(sink.count == 2u && sink.bytes[1] == byte);
    }
    ibmpc_hardware_chips_xtkeyboard_reset(keyboard);
    sink = (ibmpc_hardware_test_chips_xtkeyboard_receiver){0};
    ibmpc_hardware_chips_xtkeyboard_set_lines(keyboard, LIB_FALSE, LIB_FALSE);
    byte = 0x1eu;
    lib_test_assert(ibmpc_hardware_chips_xtkeyboard_receive_native_bytes(keyboard, &byte, 1u) == LIB_STATUS_OK);
    ibmpc_hardware_chips_xtkeyboard_advance(keyboard, 10u);
    byte = 0x30u;
    lib_test_assert(ibmpc_hardware_chips_xtkeyboard_receive_native_bytes(keyboard, &byte, 1u) == LIB_STATUS_OK);
    ibmpc_hardware_chips_xtkeyboard_advance(keyboard, 10u);
    byte = 0x9eu;
    lib_test_assert(ibmpc_hardware_chips_xtkeyboard_receive_native_bytes(keyboard, &byte, 1u) == LIB_STATUS_OK);
    ibmpc_hardware_chips_xtkeyboard_advance(keyboard, 10u);
    lib_test_assert(ibmpc_hardware_chips_xtkeyboard_ticks_until_event(keyboard, &deadline) == LIB_STATUS_OK && deadline == 10u);
    ibmpc_hardware_chips_xtkeyboard_advance(keyboard, 20u);
    lib_test_assert(sink.count == 4u && sink.bytes[3] == 0x30u);
    ibmpc_hardware_chips_xtkeyboard_reset(keyboard);
    lib_test_assert(ibmpc_hardware_chips_xtkeyboard_ticks_until_event(keyboard, &deadline) == LIB_STATUS_UNSUPPORTED);
    ibmpc_hardware_chips_xtkeyboard_destroy(keyboard);
    {
        ibmpc_hardware_chips_xtkeyboard_timing invalid = timing;
        invalid.repeat_period_ticks = 0u;
        lib_test_assert(ibmpc_hardware_chips_xtkeyboard_create(&invalid, ibmpc_hardware_test_chips_xtkeyboard_receive, &sink, &keyboard) == LIB_STATUS_INVALID_ARGUMENT);
        lib_test_assert(keyboard == LIB_NULL);
        invalid = (ibmpc_hardware_chips_xtkeyboard_timing){0u, 0u, 0u, 0u, 30u, 20u};
        lib_test_assert(ibmpc_hardware_chips_xtkeyboard_create(&invalid, ibmpc_hardware_test_chips_xtkeyboard_receive, &sink, &keyboard) == LIB_STATUS_INVALID_ARGUMENT);
        lib_test_assert(keyboard == LIB_NULL);
    }
}

int main(void)
{
    const ibmpc_hardware_chips_xtkeyboard_timing timing = {12500u, 300000u, 60u, 25u, 0u, 0u};
    const ibmpc_hardware_chips_xtkeyboard_timing disabled = {0u, 0u, 0u, 0u, 0u, 0u};
    const ibmpc_hardware_chips_xtkeyboard_timing invalid = {1u, 0u, 1u, 1u, 0u, 0u};
    ibmpc_hardware_test_chips_xtkeyboard_receiver sink = {0};
    ibmpc_hardware_chips_xtkeyboard_device *keyboard = LIB_NULL;
    lib_u8 bytes[17];
    lib_u64 deadline = 0u;
    lib_test_assert(ibmpc_hardware_chips_xtkeyboard_create(&invalid, ibmpc_hardware_test_chips_xtkeyboard_receive, &sink, &keyboard) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(keyboard == LIB_NULL);
    lib_test_assert(ibmpc_hardware_chips_xtkeyboard_create(&timing, LIB_NULL, &sink, &keyboard) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(ibmpc_hardware_chips_xtkeyboard_create(&timing, ibmpc_hardware_test_chips_xtkeyboard_receive, &sink, &keyboard) == LIB_STATUS_OK);
    for (lib_size index = 0u; index < sizeof(bytes); ++index) bytes[index] = (lib_u8)(0x10u + index);
    ibmpc_hardware_chips_xtkeyboard_set_lines(keyboard, LIB_FALSE, LIB_FALSE);
    lib_test_assert(ibmpc_hardware_chips_xtkeyboard_receive_native_bytes(keyboard, bytes, 1u) == LIB_STATUS_OK);
    ibmpc_hardware_chips_xtkeyboard_advance(keyboard, 10u);
    ibmpc_hardware_chips_xtkeyboard_set_lines(keyboard, LIB_TRUE, LIB_FALSE);
    ibmpc_hardware_chips_xtkeyboard_advance(keyboard, 100u);
    lib_test_assert(sink.count == 0u);
    lib_test_assert(ibmpc_hardware_chips_xtkeyboard_ticks_until_event(keyboard, &deadline) == LIB_STATUS_UNSUPPORTED);
    ibmpc_hardware_chips_xtkeyboard_set_lines(keyboard, LIB_FALSE, LIB_FALSE);
    lib_test_assert(ibmpc_hardware_chips_xtkeyboard_ticks_until_event(keyboard, &deadline) == LIB_STATUS_OK && deadline == 50u);
    ibmpc_hardware_chips_xtkeyboard_advance(keyboard, 250u);
    lib_test_assert(sink.count == 1u && sink.bytes[0] == bytes[0]);
    ibmpc_hardware_chips_xtkeyboard_reset(keyboard);
    sink = (ibmpc_hardware_test_chips_xtkeyboard_receiver){0};
    lib_test_assert(ibmpc_hardware_chips_xtkeyboard_receive_native_bytes(keyboard, bytes, 16u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_chips_xtkeyboard_receive_native_bytes(keyboard, bytes + 16u, 1u) == LIB_STATUS_OK);
    ibmpc_hardware_chips_xtkeyboard_set_lines(keyboard, LIB_FALSE, LIB_FALSE);
    for (lib_size index = 0u; index < 16u; ++index) {
        ibmpc_hardware_chips_xtkeyboard_advance(keyboard, 260u);
        lib_test_assert(sink.count == index + 1u);
        lib_test_assert(sink.bytes[index] == (index == 15u ? 0xffu : bytes[index]));
        ibmpc_hardware_chips_xtkeyboard_receiver_ready(keyboard);
    }
    lib_test_assert(ibmpc_hardware_chips_xtkeyboard_ticks_until_event(keyboard, &deadline) == LIB_STATUS_UNSUPPORTED);
    ibmpc_hardware_chips_xtkeyboard_reset(keyboard);
    sink = (ibmpc_hardware_test_chips_xtkeyboard_receiver){0};
    lib_test_assert(ibmpc_hardware_chips_xtkeyboard_receive_native_bytes(keyboard, bytes, 17u) == LIB_STATUS_OK);
    ibmpc_hardware_chips_xtkeyboard_set_lines(keyboard, LIB_FALSE, LIB_FALSE);
    ibmpc_hardware_chips_xtkeyboard_advance(keyboard, 260u);
    lib_test_assert(sink.count == 1u && sink.bytes[0] == 0xffu);
    ibmpc_hardware_chips_xtkeyboard_destroy(keyboard);
    lib_test_assert(ibmpc_hardware_chips_xtkeyboard_create(&disabled, ibmpc_hardware_test_chips_xtkeyboard_receive, &sink, &keyboard) == LIB_STATUS_OK);
    ibmpc_hardware_chips_xtkeyboard_advance(keyboard, LIB_UINT64_MAX);
    ibmpc_hardware_chips_xtkeyboard_set_lines(keyboard, LIB_FALSE, LIB_FALSE);
    lib_test_assert(ibmpc_hardware_chips_xtkeyboard_receive_native_bytes(keyboard, bytes, 1u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_chips_xtkeyboard_ticks_until_event(keyboard, &deadline) == LIB_STATUS_UNSUPPORTED);
    ibmpc_hardware_chips_xtkeyboard_destroy(keyboard);
    ibmpc_hardware_test_chips_xtkeyboard_refused_completion(LIB_FALSE, LIB_FALSE);
    ibmpc_hardware_test_chips_xtkeyboard_refused_completion(LIB_TRUE, LIB_FALSE);
    ibmpc_hardware_test_chips_xtkeyboard_refused_completion(LIB_FALSE, LIB_TRUE);
    ibmpc_hardware_test_chips_xtkeyboard_refused_completion(LIB_TRUE, LIB_TRUE);
    ibmpc_hardware_test_chips_xtkeyboard_inhibited_bat(LIB_TRUE);
    ibmpc_hardware_test_chips_xtkeyboard_inhibited_bat(LIB_FALSE);
    ibmpc_hardware_test_chips_xtkeyboard_line_reset_discards_input();
    ibmpc_hardware_test_chips_xtkeyboard_typematic();
    return 0;
}
