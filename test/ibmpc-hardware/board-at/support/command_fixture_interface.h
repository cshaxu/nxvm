#ifndef IBMPC_HARDWARE_TEST_BOARD_AT_SUPPORT_COMMAND_FIXTURE_INTERFACE_H
#define IBMPC_HARDWARE_TEST_BOARD_AT_SUPPORT_COMMAND_FIXTURE_INTERFACE_H
#include "ibmpc-hardware/board-at/kbc_interface.h"
#include "x86-core-base/machine/port_interface.h"

/* Fixture command replies use the production ports and configured deadline.
 * The bounded loop accommodates the profile's status-poll delivery contract. */
static lib_i32 ibmpc_hardware_test_board_at_support_kbc_test_read_reply(ibmpc_hardware_board_at_kbc *kbc, x86_core_base_machine_context *machine)
{
    lib_u8 attempt;
    for (attempt = 0u; attempt < 8u; ++attempt) {
        lib_u64 ticks;
        lib_u32 value;
        if (x86_core_base_machine_bus_read(machine, 0x64u, &value) != LIB_STATUS_OK) return -1;
        if ((value & 0x01u) != 0u) {
            if (x86_core_base_machine_bus_read(machine, 0x60u, &value) != LIB_STATUS_OK) return -1;
            return (lib_u8)value;
        }
        if (ibmpc_hardware_board_at_kbc_ticks_until_event(kbc, &ticks) == LIB_STATUS_OK) {
            ibmpc_hardware_board_at_kbc_advance(kbc, ticks);
        }
    }
    return -1;
}

static lib_bool ibmpc_hardware_test_board_at_support_kbc_test_command_matches(ibmpc_hardware_board_at_kbc *kbc, x86_core_base_machine_context *machine,
    lib_u8 command, lib_u8 mask, lib_u8 expected)
{
    lib_i32 reply;
    if (x86_core_base_machine_bus_write(machine, 0x64u, command) != LIB_STATUS_OK) return LIB_FALSE;
    reply = ibmpc_hardware_test_board_at_support_kbc_test_read_reply(kbc, machine);
    return reply >= 0 && (reply & mask) == expected;
}
#endif
