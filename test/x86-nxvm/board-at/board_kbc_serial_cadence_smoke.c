#include "lib/types/file_interface.h"
#include "lib/types/scalar_interface.h"
#include "x86-nxvm/board-at/kbc_interface.h"
#include "kbc_fixture_interface.h"

#define KBC_OUTPUT_BUFFER_FULL 0x01u

lib_i32 main(void)
{
    static const lib_u8 bytes[] = { 0x1eu, 0x30u };
    t_kbc *kbc = LIB_NULL;
    x86_core_machine *port = test_kbc_create(&kbc);
    lib_i32 failed = 0;
    lib_u64 ticks = 0u;

    test_kbc_port_write(port, 0x0064u, 0x60u);
    test_kbc_port_write(port, 0x0060u, 0x07u);
    x86_nxvm_board_kbc_set_serial_delivery_timing(kbc, 2u);
    failed |= x86_nxvm_board_kbc_submit_native_bytes(kbc, bytes, sizeof(bytes)) != LIB_STATUS_OK ||
        (test_kbc_port_read(port, 0x64u) & KBC_OUTPUT_BUFFER_FULL) != 0u;
    failed |= x86_nxvm_board_kbc_ticks_until_event(kbc, &ticks) != LIB_STATUS_OK || ticks != 2u;
    x86_nxvm_board_kbc_advance(kbc, 1u);
    failed |= (test_kbc_port_read(port, 0x64u) & KBC_OUTPUT_BUFFER_FULL) != 0u;
    x86_nxvm_board_kbc_advance(kbc, 1u);
    failed |= (lib_u8)test_kbc_port_read(port, 0x0060u) != 0x1eu;
    x86_nxvm_board_kbc_advance(kbc, 1u);
    failed |= (test_kbc_port_read(port, 0x64u) & KBC_OUTPUT_BUFFER_FULL) != 0u;
    x86_nxvm_board_kbc_advance(kbc, 1u);
    failed |= (lib_u8)test_kbc_port_read(port, 0x0060u) != 0x30u;
    failed |= x86_nxvm_board_kbc_submit_native_byte(kbc, 0x2eu) != LIB_STATUS_OK;
    x86_nxvm_board_kbc_reset(kbc);
    failed |= (test_kbc_port_read(port, 0x64u) & KBC_OUTPUT_BUFFER_FULL) != 0u ||
        x86_nxvm_board_kbc_ticks_until_event(kbc, &ticks) != LIB_STATUS_INVALID_STATE;
    x86_nxvm_board_kbc_advance(kbc, 10u);
    failed |= (test_kbc_port_read(port, 0x64u) & KBC_OUTPUT_BUFFER_FULL) != 0u;
    failed |= x86_nxvm_board_kbc_submit_native_byte(kbc, 0x05u) != LIB_STATUS_OK;
    x86_nxvm_board_kbc_advance(kbc, 1u);
    failed |= (test_kbc_port_read(port, 0x64u) & KBC_OUTPUT_BUFFER_FULL) != 0u;
    x86_nxvm_board_kbc_advance(kbc, 1u);
    failed |= (lib_u8)test_kbc_port_read(port, 0x60u) != 0x3bu;
    x86_nxvm_board_kbc_destroy(kbc);
    x86_core_machine_destroy(port);
    if (failed) return 1;
    lib_c_printf("KBC-SERIAL-CADENCE:OK\n");
    return 0;
}
