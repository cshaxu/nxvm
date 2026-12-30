#include "state_fixture_interface.h"
#include "ibmpc-hardware/board-at/kbc.h"

static lib_status ibmpc_hardware_test_board_at_support_admit_byte(ibmpc_hardware_chips_keyboard_device *keyboard, lib_u8 byte)
{
    lib_u8 output;
    lib_size count;
    return ibmpc_hardware_chips_keyboard_admit(keyboard, &byte, 1u, &output, 1u, &count);
}

static lib_status ibmpc_hardware_test_board_at_support_keyboard_repeat(void *context, const lib_u8 *bytes, lib_size count)
{
    if (count != 1u) return LIB_STATUS_INVALID_ARGUMENT;
    *(lib_u8 *)context = bytes[0];
    return LIB_STATUS_OK;
}

lib_i32 ibmpc_hardware_test_board_at_support_keyboard_repeat_cadence(ibmpc_hardware_board_at_kbc *kbc, lib_u64 initial_ticks,
    lib_u64 repeat_ticks)
{
    ibmpc_hardware_chips_keyboard_device *keyboard = kbc->connect.keyboard;
    ibmpc_hardware_chips_keyboard_signals signals;
    lib_u8 repeated = 0u;
    lib_i32 failed = 0;
    failed = failed || ibmpc_hardware_test_board_at_support_admit_byte(keyboard, 0x1cu) != LIB_STATUS_OK;
    signals = ibmpc_hardware_chips_keyboard_get_signals(keyboard);
    failed = failed || signals.repeat_bytes == 0u || signals.repeat_ticks != initial_ticks;
    failed = failed || ibmpc_hardware_chips_keyboard_advance(keyboard, initial_ticks - 1u, ibmpc_hardware_test_board_at_support_keyboard_repeat, &repeated) ||
        repeated != 0u;
    failed = failed || !ibmpc_hardware_chips_keyboard_advance(keyboard, 1u, ibmpc_hardware_test_board_at_support_keyboard_repeat, &repeated) ||
        repeated != 0x1cu;
    signals = ibmpc_hardware_chips_keyboard_get_signals(keyboard);
    failed = failed || signals.repeat_bytes == 0u || signals.repeat_ticks != repeat_ticks;
    failed = failed || ibmpc_hardware_test_board_at_support_admit_byte(keyboard, 0xf0u) != LIB_STATUS_OK;
    failed = failed || ibmpc_hardware_test_board_at_support_admit_byte(keyboard, 0x1cu) != LIB_STATUS_OK;
    return failed;
}

lib_bool ibmpc_hardware_test_board_at_support_kbc_aux_enabled(const ibmpc_hardware_board_at_kbc *kbc)
{
    return ibmpc_hardware_chips_kbc8042_aux_enabled(kbc->chip);
}

lib_bool ibmpc_hardware_test_board_at_support_keyboard_scanning(const ibmpc_hardware_board_at_kbc *kbc)
{
    return ibmpc_hardware_chips_keyboard_get_signals(kbc->connect.keyboard).scanning;
}
