#include "lib/types/file_interface.h"
#include "lib/types/scalar_interface.h"
#include "ibmpc-hardware/board-at/kbc_interface.h"
#include "kbc_fixture_interface.h"

#define IBMPC_HARDWARE_TEST_BOARD_AT_KBC_OUTPUT_BUFFER_FULL 0x01u

lib_i32 main(void)
{
    static const lib_u8 bytes[] = { 0x1eu, 0x30u };
    ibmpc_hardware_board_at_kbc *kbc = LIB_NULL;
    x86_core_base_machine_context *port = ibmpc_hardware_test_board_at_kbc_create(&kbc);
    lib_i32 failed = 0;
    lib_u64 ticks = 0u;

    ibmpc_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0x60u);
    ibmpc_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0x07u);
    ibmpc_hardware_board_at_kbc_set_serial_delivery_timing(kbc, 2u);
    failed |= ibmpc_hardware_board_at_kbc_submit_native_bytes(kbc, bytes, sizeof(bytes)) != LIB_STATUS_OK ||
        (ibmpc_hardware_test_board_at_kbc_port_read(port, 0x64u) & IBMPC_HARDWARE_TEST_BOARD_AT_KBC_OUTPUT_BUFFER_FULL) != 0u;
    failed |= ibmpc_hardware_board_at_kbc_ticks_until_event(kbc, &ticks) != LIB_STATUS_OK || ticks != 2u;
    ibmpc_hardware_board_at_kbc_advance(kbc, 1u);
    failed |= (ibmpc_hardware_test_board_at_kbc_port_read(port, 0x64u) & IBMPC_HARDWARE_TEST_BOARD_AT_KBC_OUTPUT_BUFFER_FULL) != 0u;
    ibmpc_hardware_board_at_kbc_advance(kbc, 1u);
    failed |= (lib_u8)ibmpc_hardware_test_board_at_kbc_port_read(port, 0x0060u) != 0x1eu;
    ibmpc_hardware_board_at_kbc_advance(kbc, 1u);
    failed |= (ibmpc_hardware_test_board_at_kbc_port_read(port, 0x64u) & IBMPC_HARDWARE_TEST_BOARD_AT_KBC_OUTPUT_BUFFER_FULL) != 0u;
    ibmpc_hardware_board_at_kbc_advance(kbc, 1u);
    failed |= (lib_u8)ibmpc_hardware_test_board_at_kbc_port_read(port, 0x0060u) != 0x30u;
    failed |= ibmpc_hardware_board_at_kbc_submit_native_byte(kbc, 0x2eu) != LIB_STATUS_OK;
    ibmpc_hardware_board_at_kbc_reset(kbc);
    failed |= (ibmpc_hardware_test_board_at_kbc_port_read(port, 0x64u) & IBMPC_HARDWARE_TEST_BOARD_AT_KBC_OUTPUT_BUFFER_FULL) != 0u ||
        ibmpc_hardware_board_at_kbc_ticks_until_event(kbc, &ticks) != LIB_STATUS_INVALID_STATE;
    ibmpc_hardware_board_at_kbc_advance(kbc, 10u);
    failed |= (ibmpc_hardware_test_board_at_kbc_port_read(port, 0x64u) & IBMPC_HARDWARE_TEST_BOARD_AT_KBC_OUTPUT_BUFFER_FULL) != 0u;
    failed |= ibmpc_hardware_board_at_kbc_submit_native_byte(kbc, 0x05u) != LIB_STATUS_OK;
    ibmpc_hardware_board_at_kbc_advance(kbc, 1u);
    failed |= (ibmpc_hardware_test_board_at_kbc_port_read(port, 0x64u) & IBMPC_HARDWARE_TEST_BOARD_AT_KBC_OUTPUT_BUFFER_FULL) != 0u;
    ibmpc_hardware_board_at_kbc_advance(kbc, 1u);
    failed |= (lib_u8)ibmpc_hardware_test_board_at_kbc_port_read(port, 0x60u) != 0x3bu;
    ibmpc_hardware_board_at_kbc_destroy(kbc);
    x86_core_base_machine_destroy(port);
    if (failed) return 1;
    lib_c_printf("KBC-SERIAL-CADENCE:OK\n");
    return 0;
}
