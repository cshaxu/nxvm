#include "lib/types/file_interface.h"
#include "lib/types/scalar_interface.h"
#include "../board-at/controller_fixture_interface.h"
#include "nxvm-hardware/board-base/pic_bus_interface.h"
#include "../board-at/kbc_fixture_interface.h"
#include "kbc_irq_fixture.h"

static lib_u8 nxvm_hardware_test_board_base_read_port(x86_core_base_machine_context *port, lib_u16 id)
{
    return (lib_u8)nxvm_hardware_test_board_at_kbc_port_read(port, id);
}

static void nxvm_hardware_test_board_base_initialize_pic(x86_core_base_machine_context *port)
{
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0020u, 0x11u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0021u, 0x08u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0021u, 0x04u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0021u, 0x01u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x00a0u, 0x11u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x00a1u, 0x70u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x00a1u, 0x02u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x00a1u, 0x01u);
}

static lib_i32 nxvm_hardware_test_board_base_take_aux_byte(x86_core_base_machine_context *port, nxvm_hardware_board_base_pic_bus *master, nxvm_hardware_board_base_pic_bus *slave,
    lib_u8 expected)
{
    nxvm_hardware_board_base_pic_refresh(master, slave);
    if ((nxvm_hardware_test_board_base_read_port(port, 0x0064u) & (NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_OBF | NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_AUX)) !=
        (NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_OBF | NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_AUX) ||
        nxvm_hardware_board_base_pic_get_interrupt(master, slave) != 0x74u ||
        nxvm_hardware_test_board_base_read_port(port, 0x0060u) != expected) return 0;
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x00a0u, 0x20u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0020u, 0x20u);
    return 1;
}

static void nxvm_hardware_test_board_base_send_aux_command(x86_core_base_machine_context *port, lib_u8 command)
{
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0xd4u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, command);
}

static void nxvm_hardware_test_board_base_send_aux_parameter(x86_core_base_machine_context *port, lib_u8 value)
{
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0xd4u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, value);
}

lib_i32 main(void)
{
    nxvm_hardware_board_at_kbc *kbc = LIB_NULL;
    nxvm_hardware_test_board_base_kbc_irq_wiring irq = {0};
    nxvm_hardware_board_base_pic_bus *master = LIB_NULL;
    nxvm_hardware_board_base_pic_bus *slave = LIB_NULL;
    x86_core_base_machine_context *machine = nxvm_hardware_test_board_at_kbc_create(&kbc);
    x86_core_base_machine_context *port = machine;
    lib_i32 failed = 0;
    lib_i32 stage = 1;
    lib_u8 index;

    if (nxvm_hardware_board_base_pic_initialize(&master, &slave, machine,
            NXVM_HARDWARE_BOARD_BASE_PIC_TOPOLOGY_CASCADED) != LIB_STATUS_OK ||
        nxvm_hardware_test_board_base_kbc_bind_irq(&irq, master, slave) != LIB_STATUS_OK) {
        failed = 1;
        goto done;
    }
    nxvm_hardware_board_at_kbc_bind_core_services(kbc, nxvm_hardware_test_board_base_kbc_irq_output, &irq,
        LIB_NULL, LIB_NULL, LIB_NULL, LIB_NULL, LIB_TRUE);
    nxvm_hardware_test_board_base_initialize_pic(port);

    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0x20u);
    failed |= (nxvm_hardware_test_board_base_read_port(port, 0x0064u) & NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_AUX) != 0u;
    failed |= nxvm_hardware_test_board_base_read_port(port, 0x0060u) != 0x43u;
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0xa9u);
    failed |= (nxvm_hardware_test_board_base_read_port(port, 0x0064u) & NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_AUX) != 0u;
    failed |= nxvm_hardware_board_base_pic_scan_interrupt(master, slave);
    failed |= nxvm_hardware_test_board_base_read_port(port, 0x0060u) != 0x00u;

    /* BIOS C206h uses E6h through the 8042 auxiliary channel. */
    nxvm_hardware_test_board_base_send_aux_command(port, 0xe6u);
    failed |= !nxvm_hardware_test_board_base_take_aux_byte(port, master, slave, 0xfau);
    nxvm_hardware_test_board_base_send_aux_command(port, 0xf2u);
    failed |= !nxvm_hardware_test_board_base_take_aux_byte(port, master, slave, 0xfau);
    failed |= !nxvm_hardware_test_board_base_take_aux_byte(port, master, slave, 0x00u);
    stage = 2;
    nxvm_hardware_test_board_base_send_aux_command(port, 0xf4u);
    failed |= !nxvm_hardware_test_board_base_take_aux_byte(port, master, slave, 0xfau);
    failed |= nxvm_hardware_board_at_kbc_submit_aux_report(kbc, 5, -3, 0x01u) !=
        LIB_STATUS_OK;
    failed |= !nxvm_hardware_test_board_base_take_aux_byte(port, master, slave, 0x29u);
    failed |= !nxvm_hardware_test_board_base_take_aux_byte(port, master, slave, 0x05u);
    failed |= !nxvm_hardware_test_board_base_take_aux_byte(port, master, slave, 0xfdu);

    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0xa7u);
    failed |= nxvm_hardware_board_at_kbc_submit_aux_report(kbc, 1, 1, 0x01u) !=
        LIB_STATUS_INVALID_STATE;
    nxvm_hardware_board_base_pic_refresh(master, slave);
    failed |= nxvm_hardware_board_base_pic_scan_interrupt(master, slave);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0xa8u);
    failed |= nxvm_hardware_board_at_kbc_submit_aux_report(kbc, 1, 1, 0x01u) !=
        LIB_STATUS_OK;
    failed |= !nxvm_hardware_test_board_base_take_aux_byte(port, master, slave, 0x09u);
    failed |= !nxvm_hardware_test_board_base_take_aux_byte(port, master, slave, 0x01u);
    failed |= !nxvm_hardware_test_board_base_take_aux_byte(port, master, slave, 0x01u);

    nxvm_hardware_test_board_base_send_aux_command(port, 0xf5u);
    failed |= !nxvm_hardware_test_board_base_take_aux_byte(port, master, slave, 0xfau);
    failed |= nxvm_hardware_board_at_kbc_submit_aux_report(kbc, 1, 1, 0u) !=
        LIB_STATUS_INVALID_STATE;
    failed |= nxvm_hardware_board_at_kbc_submit_native_byte(kbc, 0x1eu) != LIB_STATUS_OK;
    failed |= (nxvm_hardware_test_board_base_read_port(port, 0x0064u) & NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_AUX) != 0u;
    nxvm_hardware_board_base_pic_refresh(master, slave);
    failed |= nxvm_hardware_board_base_pic_get_interrupt(master, slave) != 0x09u;
    failed |= nxvm_hardware_test_board_base_read_port(port, 0x0060u) != 0x03u;
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0020u, 0x20u);

    nxvm_hardware_test_board_base_send_aux_command(port, 0xf4u);
    failed |= !nxvm_hardware_test_board_base_take_aux_byte(port, master, slave, 0xfau);
    nxvm_hardware_test_board_base_send_aux_command(port, 0xf3u);
    failed |= !nxvm_hardware_test_board_base_take_aux_byte(port, master, slave, 0xfau);
    nxvm_hardware_test_board_base_send_aux_parameter(port, 200u);
    failed |= !nxvm_hardware_test_board_base_take_aux_byte(port, master, slave, 0xfau);
    nxvm_hardware_test_board_base_send_aux_command(port, 0xf3u);
    failed |= !nxvm_hardware_test_board_base_take_aux_byte(port, master, slave, 0xfau);
    nxvm_hardware_test_board_base_send_aux_parameter(port, 15u);
    failed |= !nxvm_hardware_test_board_base_take_aux_byte(port, master, slave, 0xfeu);
    nxvm_hardware_test_board_base_send_aux_command(port, 0xe8u);
    failed |= !nxvm_hardware_test_board_base_take_aux_byte(port, master, slave, 0xfau);
    nxvm_hardware_test_board_base_send_aux_parameter(port, 3u);
    failed |= !nxvm_hardware_test_board_base_take_aux_byte(port, master, slave, 0xfau);
    nxvm_hardware_test_board_base_send_aux_command(port, 0xe8u);
    failed |= !nxvm_hardware_test_board_base_take_aux_byte(port, master, slave, 0xfau);
    nxvm_hardware_test_board_base_send_aux_parameter(port, 4u);
    failed |= !nxvm_hardware_test_board_base_take_aux_byte(port, master, slave, 0xfeu);

    if (failed) {
        lib_c_fprintf(lib_c_stderr, "M5::AUX:PORT:FAIL:CONFIG\n");
        goto done;
    }
    stage = 3;
    nxvm_hardware_test_board_base_send_aux_command(port, 0xe9u);
    failed |= nxvm_hardware_board_at_kbc_submit_aux_report(kbc, 1, 1, 0x01u) !=
        LIB_STATUS_OK;
    failed |= !nxvm_hardware_test_board_base_take_aux_byte(port, master, slave, 0xfau);
    failed |= !nxvm_hardware_test_board_base_take_aux_byte(port, master, slave, 0x21u);
    failed |= !nxvm_hardware_test_board_base_take_aux_byte(port, master, slave, 0x03u);
    failed |= !nxvm_hardware_test_board_base_take_aux_byte(port, master, slave, 200u);
    failed |= !nxvm_hardware_test_board_base_take_aux_byte(port, master, slave, 0x09u);
    failed |= !nxvm_hardware_test_board_base_take_aux_byte(port, master, slave, 0x01u);
    failed |= !nxvm_hardware_test_board_base_take_aux_byte(port, master, slave, 0x01u);
    if (failed) {
        lib_c_fprintf(lib_c_stderr, "M5::AUX:PORT:FAIL:E9-ORDER:status=%02X:bat=%u\n",
            (unsigned int)nxvm_hardware_test_board_base_read_port(port, 0x64u),
            (unsigned int)nxvm_hardware_test_board_at_kbc_signals(kbc).bat_ready);
        goto done;
    }
    stage = 4;
    nxvm_hardware_test_board_base_send_aux_command(port, 0xe9u);
    failed |= !nxvm_hardware_test_board_base_take_aux_byte(port, master, slave, 0xfau);
    failed |= !nxvm_hardware_test_board_base_take_aux_byte(port, master, slave, 0x21u);
    failed |= !nxvm_hardware_test_board_base_take_aux_byte(port, master, slave, 0x03u);
    failed |= !nxvm_hardware_test_board_base_take_aux_byte(port, master, slave, 200u);
    if (failed) {
        lib_c_fprintf(lib_c_stderr, "M5::AUX:PORT:FAIL:E9-BUTTONS\n");
        goto done;
    }
    stage = 5;
    nxvm_hardware_test_board_base_send_aux_command(port, 0xf6u);
    if (!nxvm_hardware_test_board_base_take_aux_byte(port, master, slave, 0xfau)) {
        lib_c_fprintf(lib_c_stderr, "M5::AUX:PORT:FAIL:F6\n");
        failed = 1;
    }
    nxvm_hardware_test_board_base_send_aux_command(port, 0xe9u);
    if (!nxvm_hardware_test_board_base_take_aux_byte(port, master, slave, 0xfau)) {
        lib_c_fprintf(lib_c_stderr, "M5::AUX:PORT:FAIL:E9-ACK\n");
        failed = 1;
    }
    if (!nxvm_hardware_test_board_base_take_aux_byte(port, master, slave, 0x00u)) {
        lib_c_fprintf(lib_c_stderr, "M5::AUX:PORT:FAIL:E9-STATUS\n");
        failed = 1;
    }
    if (!nxvm_hardware_test_board_base_take_aux_byte(port, master, slave, 0x02u)) {
        lib_c_fprintf(lib_c_stderr, "M5::AUX:PORT:FAIL:E9-RESOLUTION\n");
        failed = 1;
    }
    if (!nxvm_hardware_test_board_base_take_aux_byte(port, master, slave, 100u)) {
        lib_c_fprintf(lib_c_stderr, "M5::AUX:PORT:FAIL:E9-RATE\n");
        failed = 1;
    }

    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0x60u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0x05u);
    nxvm_hardware_test_board_base_send_aux_command(port, 0xf2u);
    failed |= (nxvm_hardware_test_board_base_read_port(port, 0x0064u) & (NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_OBF | NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_AUX)) !=
        (NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_OBF | NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_AUX) ||
        nxvm_hardware_board_base_pic_scan_interrupt(master, slave) ||
        nxvm_hardware_test_board_base_read_port(port, 0x0060u) != 0xfau ||
        nxvm_hardware_test_board_base_read_port(port, 0x0060u) != 0x00u;
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0x60u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0x07u);

    nxvm_hardware_board_at_kbc_set_command_response_timing(kbc, 2u);
    nxvm_hardware_test_board_base_send_aux_command(port, 0xf2u);
    failed |= (nxvm_hardware_test_board_base_read_port(port, 0x0064u) & NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_OBF) != 0u;
    nxvm_hardware_board_at_kbc_advance(kbc, 1u);
    failed |= (nxvm_hardware_test_board_base_read_port(port, 0x0064u) & NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_OBF) != 0u;
    nxvm_hardware_board_at_kbc_advance(kbc, 1u);
    failed |= !nxvm_hardware_test_board_base_take_aux_byte(port, master, slave, 0xfau) ||
        !nxvm_hardware_test_board_base_take_aux_byte(port, master, slave, 0x00u);
    nxvm_hardware_board_at_kbc_set_command_response_timing(kbc, 0u);

    nxvm_hardware_test_board_base_send_aux_command(port, 0xf4u);
    failed |= !nxvm_hardware_test_board_base_take_aux_byte(port, master, slave, 0xfau) ||
        nxvm_hardware_board_at_kbc_submit_aux_report(kbc, 0, 0, 0u) != LIB_STATUS_OK ||
        (nxvm_hardware_test_board_base_read_port(port, 0x0064u) & NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_OBF) != 0u ||
        nxvm_hardware_board_at_kbc_submit_aux_report(kbc, 300, -300, 0u) != LIB_STATUS_OK ||
        !nxvm_hardware_test_board_base_take_aux_byte(port, master, slave, 0xe8u) ||
        !nxvm_hardware_test_board_base_take_aux_byte(port, master, slave, 0xffu) ||
        !nxvm_hardware_test_board_base_take_aux_byte(port, master, slave, 0x00u);

    nxvm_hardware_test_board_base_send_aux_command(port, 0xefu);
    failed |= !nxvm_hardware_test_board_base_take_aux_byte(port, master, slave, 0xfeu);
    nxvm_hardware_test_board_base_send_aux_command(port, 0xffu);
    failed |= !nxvm_hardware_test_board_base_take_aux_byte(port, master, slave, 0xfau) ||
        !nxvm_hardware_test_board_base_take_aux_byte(port, master, slave, 0xaau) ||
        !nxvm_hardware_test_board_base_take_aux_byte(port, master, slave, 0x00u);
    nxvm_hardware_test_board_base_send_aux_command(port, 0xe9u);
    failed |= !nxvm_hardware_test_board_base_take_aux_byte(port, master, slave, 0xfau) ||
        !nxvm_hardware_test_board_base_take_aux_byte(port, master, slave, 0x00u) ||
        !nxvm_hardware_test_board_base_take_aux_byte(port, master, slave, 0x02u) ||
        !nxvm_hardware_test_board_base_take_aux_byte(port, master, slave, 100u) ||
        nxvm_hardware_board_at_kbc_submit_aux_report(kbc, 1, 1, 0u) !=
            LIB_STATUS_INVALID_STATE;

    nxvm_hardware_test_board_base_send_aux_command(port, 0xf4u);
    failed |= !nxvm_hardware_test_board_base_take_aux_byte(port, master, slave, 0xfau) ||
        nxvm_hardware_board_at_kbc_submit_aux_report(kbc, 1, 1, 0u) != LIB_STATUS_OK ||
        !nxvm_hardware_board_base_pic_irq_source_is_asserted(irq.auxiliary);
    /* Keyboard scan bytes and AUX packets now have distinct device-side
     * admission queues.  Fill the KBC-visible AUX FIFO independently: 3
     * initial packet bytes plus these packets leave one byte, so the next
     * complete packet must be rejected atomically. */
    for (index = 0u; index < 20u; ++index) {
        failed |= nxvm_hardware_board_at_kbc_submit_aux_report(kbc,
            (lib_i16)(index + 1u), 0, 0u) != LIB_STATUS_OK;
    }
    failed |= nxvm_hardware_board_at_kbc_submit_aux_report(kbc, 2, 2, 1u) !=
        LIB_STATUS_INVALID_STATE ||
        nxvm_hardware_board_at_kbc_submit_aux_report(kbc, 0, 0, 0u) != LIB_STATUS_OK;

    /* A saturated KBC output FIFO must not make keyboard serial input look
     * like AUX state.  Its private queue has its own bounded admission. */
    for (index = 0u; index < 64u; ++index) {
        failed |= nxvm_hardware_board_at_kbc_submit_native_byte(kbc, index) != LIB_STATUS_OK;
    }
    failed |= nxvm_hardware_board_at_kbc_submit_native_byte(kbc, 0u) != LIB_STATUS_NO_MEMORY;
done:
    nxvm_hardware_board_at_kbc_destroy(kbc);
    failed |= nxvm_hardware_board_base_pic_irq_source_is_asserted(irq.auxiliary);

    nxvm_hardware_board_base_pic_finalize(master, slave);
    x86_core_base_machine_destroy(machine);
    if (failed) {
        lib_c_fprintf(lib_c_stderr, "M5::AUX:PORT:FAIL:STAGE=%d\n", stage);
        return 1;
    }
    lib_c_printf("AUX:PORT:OK\n");
    return 0;
}
