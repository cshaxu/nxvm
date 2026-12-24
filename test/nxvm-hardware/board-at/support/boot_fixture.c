#include "boot_fixture_interface.h"
#include "nxvm-hardware/board-at/kbc.h"

lib_bool nxvm_hardware_test_board_at_support_at_boot_bat_ready(const nxvm_hardware_board_at_kbc *kbc)
{
    return nxvm_hardware_chips_keyboard_get_signals(kbc->connect.keyboard).bat_ready;
}

lib_status nxvm_hardware_test_board_at_support_at_boot_keyboard_repeat(const nxvm_hardware_board_at_kbc *kbc, lib_u64 *ticks)
{
    const nxvm_hardware_chips_keyboard_signals signals = nxvm_hardware_chips_keyboard_get_signals(kbc->connect.keyboard);

    if (signals.repeat_bytes == 0u) return LIB_STATUS_INVALID_STATE;
    *ticks = signals.repeat_ticks;
    return LIB_STATUS_OK;
}
