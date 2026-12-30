#include "lib/types/file_interface.h"
#include "lib/types/scalar_interface.h"
#include "../board-at/controller_fixture_interface.h"
#include "ibmpc-hardware/board-base/pic_bus_interface.h"
#include "../board-at/kbc_fixture_interface.h"
#include "kbc_irq_fixture.h"
#include "kbc_controller_fixture.h"

static lib_u8 ibmpc_hardware_test_board_base_read_port(x86_core_base_machine_context *port, lib_u16 id)
{
    return (lib_u8)ibmpc_hardware_test_board_at_kbc_port_read(port, id);
}

static lib_i32 ibmpc_hardware_test_board_base_take_aux_byte(x86_core_base_machine_context *port, ibmpc_hardware_board_base_pic_bus *master, ibmpc_hardware_board_base_pic_bus *slave,
    lib_u8 expected)
{
    ibmpc_hardware_board_base_pic_refresh(master, slave);
    if ((ibmpc_hardware_test_board_base_read_port(port, 0x0064u) & (IBMPC_HARDWARE_TEST_BOARD_AT_KBC_STATUS_OBF | IBMPC_HARDWARE_TEST_BOARD_AT_KBC_STATUS_AUX)) !=
        (IBMPC_HARDWARE_TEST_BOARD_AT_KBC_STATUS_OBF | IBMPC_HARDWARE_TEST_BOARD_AT_KBC_STATUS_AUX) ||
        ibmpc_hardware_board_base_pic_get_interrupt(master, slave) != 0x74u ||
        ibmpc_hardware_test_board_base_read_port(port, 0x0060u) != expected) return 0;
    ibmpc_hardware_test_board_at_kbc_port_write(port, 0x00a0u, 0x20u);
    ibmpc_hardware_test_board_at_kbc_port_write(port, 0x0020u, 0x20u);
    return 1;
}

static void ibmpc_hardware_test_board_base_send_aux_command(x86_core_base_machine_context *port, lib_u8 command)
{
    ibmpc_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0xd4u);
    ibmpc_hardware_test_board_at_kbc_port_write(port, 0x0060u, command);
}

static void ibmpc_hardware_test_board_base_send_aux_parameter(x86_core_base_machine_context *port, lib_u8 value)
{
    ibmpc_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0xd4u);
    ibmpc_hardware_test_board_at_kbc_port_write(port, 0x0060u, value);
}

lib_i32 main(void)
{
    ibmpc_hardware_board_at_kbc *kbc = LIB_NULL;
    ibmpc_hardware_test_board_base_kbc_irq_wiring irq = {0};
    ibmpc_hardware_board_base_pic_bus *master = LIB_NULL;
    ibmpc_hardware_board_base_pic_bus *slave = LIB_NULL;
    x86_core_base_machine_context *machine = ibmpc_hardware_test_board_at_kbc_create(&kbc);
    x86_core_base_machine_context *port = machine;
    lib_i32 failed = 0;
    lib_i32 stage = 1;
    lib_u8 index;

    if (ibmpc_hardware_board_base_pic_initialize(&master, &slave, machine,
            IBMPC_HARDWARE_BOARD_BASE_PIC_TOPOLOGY_CASCADED) != LIB_STATUS_OK ||
        ibmpc_hardware_test_board_base_kbc_bind_irq(&irq, master, slave) != LIB_STATUS_OK) {
        failed = 1;
        goto done;
    }
    ibmpc_hardware_board_at_kbc_bind_core_services(kbc, ibmpc_hardware_test_board_base_kbc_irq_output, &irq,
        LIB_NULL, LIB_NULL, LIB_NULL, LIB_NULL, LIB_TRUE);
    ibmpc_hardware_test_board_base_kbc_initialize_pic(port);

    ibmpc_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0x20u);
    failed |= (ibmpc_hardware_test_board_base_read_port(port, 0x0064u) & IBMPC_HARDWARE_TEST_BOARD_AT_KBC_STATUS_AUX) != 0u;
    failed |= ibmpc_hardware_test_board_base_read_port(port, 0x0060u) != 0x43u;
    ibmpc_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0xa9u);
    failed |= (ibmpc_hardware_test_board_base_read_port(port, 0x0064u) & IBMPC_HARDWARE_TEST_BOARD_AT_KBC_STATUS_AUX) != 0u;
    failed |= ibmpc_hardware_board_base_pic_scan_interrupt(master, slave);
    failed |= ibmpc_hardware_test_board_base_read_port(port, 0x0060u) != 0x00u;

    /* BIOS C206h uses E6h through the 8042 auxiliary channel. */
    ibmpc_hardware_test_board_base_send_aux_command(port, 0xe6u);
    failed |= !ibmpc_hardware_test_board_base_take_aux_byte(port, master, slave, 0xfau);
    ibmpc_hardware_test_board_base_send_aux_command(port, 0xf2u);
    failed |= !ibmpc_hardware_test_board_base_take_aux_byte(port, master, slave, 0xfau);
    failed |= !ibmpc_hardware_test_board_base_take_aux_byte(port, master, slave, 0x00u);
    stage = 2;
    ibmpc_hardware_test_board_base_send_aux_command(port, 0xf4u);
    failed |= !ibmpc_hardware_test_board_base_take_aux_byte(port, master, slave, 0xfau);
    failed |= ibmpc_hardware_board_at_kbc_submit_aux_report(kbc, 5, -3, 0x01u) !=
        LIB_STATUS_OK;
    failed |= !ibmpc_hardware_test_board_base_take_aux_byte(port, master, slave, 0x29u);
    failed |= !ibmpc_hardware_test_board_base_take_aux_byte(port, master, slave, 0x05u);
    failed |= !ibmpc_hardware_test_board_base_take_aux_byte(port, master, slave, 0xfdu);

    ibmpc_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0xa7u);
    failed |= ibmpc_hardware_board_at_kbc_submit_aux_report(kbc, 1, 1, 0x01u) !=
        LIB_STATUS_INVALID_STATE;
    ibmpc_hardware_board_base_pic_refresh(master, slave);
    failed |= ibmpc_hardware_board_base_pic_scan_interrupt(master, slave);
    ibmpc_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0xa8u);
    failed |= ibmpc_hardware_board_at_kbc_submit_aux_report(kbc, 1, 1, 0x01u) !=
        LIB_STATUS_OK;
    failed |= !ibmpc_hardware_test_board_base_take_aux_byte(port, master, slave, 0x09u);
    failed |= !ibmpc_hardware_test_board_base_take_aux_byte(port, master, slave, 0x01u);
    failed |= !ibmpc_hardware_test_board_base_take_aux_byte(port, master, slave, 0x01u);

    ibmpc_hardware_test_board_base_send_aux_command(port, 0xf5u);
    failed |= !ibmpc_hardware_test_board_base_take_aux_byte(port, master, slave, 0xfau);
    failed |= ibmpc_hardware_board_at_kbc_submit_aux_report(kbc, 1, 1, 0u) !=
        LIB_STATUS_INVALID_STATE;
    failed |= ibmpc_hardware_board_at_kbc_submit_native_byte(kbc, 0x1eu) != LIB_STATUS_OK;
    failed |= (ibmpc_hardware_test_board_base_read_port(port, 0x0064u) & IBMPC_HARDWARE_TEST_BOARD_AT_KBC_STATUS_AUX) != 0u;
    ibmpc_hardware_board_base_pic_refresh(master, slave);
    failed |= ibmpc_hardware_board_base_pic_get_interrupt(master, slave) != 0x09u;
    failed |= ibmpc_hardware_test_board_base_read_port(port, 0x0060u) != 0x03u;
    ibmpc_hardware_test_board_at_kbc_port_write(port, 0x0020u, 0x20u);

    ibmpc_hardware_test_board_base_send_aux_command(port, 0xf4u);
    failed |= !ibmpc_hardware_test_board_base_take_aux_byte(port, master, slave, 0xfau);
    ibmpc_hardware_test_board_base_send_aux_command(port, 0xf3u);
    failed |= !ibmpc_hardware_test_board_base_take_aux_byte(port, master, slave, 0xfau);
    ibmpc_hardware_test_board_base_send_aux_parameter(port, 200u);
    failed |= !ibmpc_hardware_test_board_base_take_aux_byte(port, master, slave, 0xfau);
    ibmpc_hardware_test_board_base_send_aux_command(port, 0xf3u);
    failed |= !ibmpc_hardware_test_board_base_take_aux_byte(port, master, slave, 0xfau);
    ibmpc_hardware_test_board_base_send_aux_parameter(port, 15u);
    failed |= !ibmpc_hardware_test_board_base_take_aux_byte(port, master, slave, 0xfeu);
    ibmpc_hardware_test_board_base_send_aux_command(port, 0xe8u);
    failed |= !ibmpc_hardware_test_board_base_take_aux_byte(port, master, slave, 0xfau);
    ibmpc_hardware_test_board_base_send_aux_parameter(port, 3u);
    failed |= !ibmpc_hardware_test_board_base_take_aux_byte(port, master, slave, 0xfau);
    ibmpc_hardware_test_board_base_send_aux_command(port, 0xe8u);
    failed |= !ibmpc_hardware_test_board_base_take_aux_byte(port, master, slave, 0xfau);
    ibmpc_hardware_test_board_base_send_aux_parameter(port, 4u);
    failed |= !ibmpc_hardware_test_board_base_take_aux_byte(port, master, slave, 0xfeu);

    if (failed) {
        lib_c_fprintf(lib_c_stderr, "M5::AUX:PORT:FAIL:CONFIG\n");
        goto done;
    }
    stage = 3;
    ibmpc_hardware_test_board_base_send_aux_command(port, 0xe9u);
    failed |= ibmpc_hardware_board_at_kbc_submit_aux_report(kbc, 1, 1, 0x01u) !=
        LIB_STATUS_OK;
    failed |= !ibmpc_hardware_test_board_base_take_aux_byte(port, master, slave, 0xfau);
    failed |= !ibmpc_hardware_test_board_base_take_aux_byte(port, master, slave, 0x21u);
    failed |= !ibmpc_hardware_test_board_base_take_aux_byte(port, master, slave, 0x03u);
    failed |= !ibmpc_hardware_test_board_base_take_aux_byte(port, master, slave, 200u);
    failed |= !ibmpc_hardware_test_board_base_take_aux_byte(port, master, slave, 0x09u);
    failed |= !ibmpc_hardware_test_board_base_take_aux_byte(port, master, slave, 0x01u);
    failed |= !ibmpc_hardware_test_board_base_take_aux_byte(port, master, slave, 0x01u);
    if (failed) {
        lib_c_fprintf(lib_c_stderr, "M5::AUX:PORT:FAIL:E9-ORDER:status=%02X:bat=%u\n",
            (unsigned int)ibmpc_hardware_test_board_base_read_port(port, 0x64u),
            (unsigned int)ibmpc_hardware_test_board_at_kbc_signals(kbc).bat_ready);
        goto done;
    }
    stage = 4;
    ibmpc_hardware_test_board_base_send_aux_command(port, 0xe9u);
    failed |= !ibmpc_hardware_test_board_base_take_aux_byte(port, master, slave, 0xfau);
    failed |= !ibmpc_hardware_test_board_base_take_aux_byte(port, master, slave, 0x21u);
    failed |= !ibmpc_hardware_test_board_base_take_aux_byte(port, master, slave, 0x03u);
    failed |= !ibmpc_hardware_test_board_base_take_aux_byte(port, master, slave, 200u);
    if (failed) {
        lib_c_fprintf(lib_c_stderr, "M5::AUX:PORT:FAIL:E9-BUTTONS\n");
        goto done;
    }
    stage = 5;
    ibmpc_hardware_test_board_base_send_aux_command(port, 0xf6u);
    if (!ibmpc_hardware_test_board_base_take_aux_byte(port, master, slave, 0xfau)) {
        lib_c_fprintf(lib_c_stderr, "M5::AUX:PORT:FAIL:F6\n");
        failed = 1;
    }
    ibmpc_hardware_test_board_base_send_aux_command(port, 0xe9u);
    if (!ibmpc_hardware_test_board_base_take_aux_byte(port, master, slave, 0xfau)) {
        lib_c_fprintf(lib_c_stderr, "M5::AUX:PORT:FAIL:E9-ACK\n");
        failed = 1;
    }
    if (!ibmpc_hardware_test_board_base_take_aux_byte(port, master, slave, 0x00u)) {
        lib_c_fprintf(lib_c_stderr, "M5::AUX:PORT:FAIL:E9-STATUS\n");
        failed = 1;
    }
    if (!ibmpc_hardware_test_board_base_take_aux_byte(port, master, slave, 0x02u)) {
        lib_c_fprintf(lib_c_stderr, "M5::AUX:PORT:FAIL:E9-RESOLUTION\n");
        failed = 1;
    }
    if (!ibmpc_hardware_test_board_base_take_aux_byte(port, master, slave, 100u)) {
        lib_c_fprintf(lib_c_stderr, "M5::AUX:PORT:FAIL:E9-RATE\n");
        failed = 1;
    }

    ibmpc_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0x60u);
    ibmpc_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0x05u);
    ibmpc_hardware_test_board_base_send_aux_command(port, 0xf2u);
    failed |= (ibmpc_hardware_test_board_base_read_port(port, 0x0064u) & (IBMPC_HARDWARE_TEST_BOARD_AT_KBC_STATUS_OBF | IBMPC_HARDWARE_TEST_BOARD_AT_KBC_STATUS_AUX)) !=
        (IBMPC_HARDWARE_TEST_BOARD_AT_KBC_STATUS_OBF | IBMPC_HARDWARE_TEST_BOARD_AT_KBC_STATUS_AUX) ||
        ibmpc_hardware_board_base_pic_scan_interrupt(master, slave) ||
        ibmpc_hardware_test_board_base_read_port(port, 0x0060u) != 0xfau ||
        ibmpc_hardware_test_board_base_read_port(port, 0x0060u) != 0x00u;
    ibmpc_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0x60u);
    ibmpc_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0x07u);

    ibmpc_hardware_board_at_kbc_set_command_response_timing(kbc, 2u);
    ibmpc_hardware_test_board_base_send_aux_command(port, 0xf2u);
    failed |= (ibmpc_hardware_test_board_base_read_port(port, 0x0064u) & IBMPC_HARDWARE_TEST_BOARD_AT_KBC_STATUS_OBF) != 0u;
    ibmpc_hardware_board_at_kbc_advance(kbc, 1u);
    failed |= (ibmpc_hardware_test_board_base_read_port(port, 0x0064u) & IBMPC_HARDWARE_TEST_BOARD_AT_KBC_STATUS_OBF) != 0u;
    ibmpc_hardware_board_at_kbc_advance(kbc, 1u);
    failed |= !ibmpc_hardware_test_board_base_take_aux_byte(port, master, slave, 0xfau) ||
        !ibmpc_hardware_test_board_base_take_aux_byte(port, master, slave, 0x00u);
    ibmpc_hardware_board_at_kbc_set_command_response_timing(kbc, 0u);

    ibmpc_hardware_test_board_base_send_aux_command(port, 0xf4u);
    failed |= !ibmpc_hardware_test_board_base_take_aux_byte(port, master, slave, 0xfau) ||
        ibmpc_hardware_board_at_kbc_submit_aux_report(kbc, 0, 0, 0u) != LIB_STATUS_OK ||
        (ibmpc_hardware_test_board_base_read_port(port, 0x0064u) & IBMPC_HARDWARE_TEST_BOARD_AT_KBC_STATUS_OBF) != 0u ||
        ibmpc_hardware_board_at_kbc_submit_aux_report(kbc, 300, -300, 0u) != LIB_STATUS_OK ||
        !ibmpc_hardware_test_board_base_take_aux_byte(port, master, slave, 0xe8u) ||
        !ibmpc_hardware_test_board_base_take_aux_byte(port, master, slave, 0xffu) ||
        !ibmpc_hardware_test_board_base_take_aux_byte(port, master, slave, 0x00u);

    ibmpc_hardware_test_board_base_send_aux_command(port, 0xefu);
    failed |= !ibmpc_hardware_test_board_base_take_aux_byte(port, master, slave, 0xfeu);
    ibmpc_hardware_test_board_base_send_aux_command(port, 0xffu);
    failed |= !ibmpc_hardware_test_board_base_take_aux_byte(port, master, slave, 0xfau) ||
        !ibmpc_hardware_test_board_base_take_aux_byte(port, master, slave, 0xaau) ||
        !ibmpc_hardware_test_board_base_take_aux_byte(port, master, slave, 0x00u);
    ibmpc_hardware_test_board_base_send_aux_command(port, 0xe9u);
    failed |= !ibmpc_hardware_test_board_base_take_aux_byte(port, master, slave, 0xfau) ||
        !ibmpc_hardware_test_board_base_take_aux_byte(port, master, slave, 0x00u) ||
        !ibmpc_hardware_test_board_base_take_aux_byte(port, master, slave, 0x02u) ||
        !ibmpc_hardware_test_board_base_take_aux_byte(port, master, slave, 100u) ||
        ibmpc_hardware_board_at_kbc_submit_aux_report(kbc, 1, 1, 0u) !=
            LIB_STATUS_INVALID_STATE;

    ibmpc_hardware_test_board_base_send_aux_command(port, 0xf4u);
    failed |= !ibmpc_hardware_test_board_base_take_aux_byte(port, master, slave, 0xfau) ||
        ibmpc_hardware_board_at_kbc_submit_aux_report(kbc, 1, 1, 0u) != LIB_STATUS_OK ||
        !ibmpc_hardware_board_base_pic_irq_source_is_asserted(irq.auxiliary);
    /* Keyboard scan bytes and AUX packets now have distinct device-side
     * admission queues.  Fill the KBC-visible AUX FIFO independently: 3
     * initial packet bytes plus these packets leave one byte, so the next
     * complete packet must be rejected atomically. */
    for (index = 0u; index < 20u; ++index) {
        failed |= ibmpc_hardware_board_at_kbc_submit_aux_report(kbc,
            (lib_i16)(index + 1u), 0, 0u) != LIB_STATUS_OK;
    }
    failed |= ibmpc_hardware_board_at_kbc_submit_aux_report(kbc, 2, 2, 1u) !=
        LIB_STATUS_INVALID_STATE ||
        ibmpc_hardware_board_at_kbc_submit_aux_report(kbc, 0, 0, 0u) != LIB_STATUS_OK;

    /* A saturated KBC output FIFO must not make keyboard serial input look
     * like AUX state.  Its private queue has its own bounded admission. */
    for (index = 0u; index < 64u; ++index) {
        failed |= ibmpc_hardware_board_at_kbc_submit_native_byte(kbc, index) != LIB_STATUS_OK;
    }
    failed |= ibmpc_hardware_board_at_kbc_submit_native_byte(kbc, 0u) != LIB_STATUS_NO_MEMORY;
done:
    ibmpc_hardware_board_at_kbc_destroy(kbc);
    failed |= ibmpc_hardware_board_base_pic_irq_source_is_asserted(irq.auxiliary);

    ibmpc_hardware_board_base_pic_finalize(master, slave);
    x86_core_base_machine_destroy(machine);
    if (failed) {
        lib_c_fprintf(lib_c_stderr, "M5::AUX:PORT:FAIL:STAGE=%d\n", stage);
        return 1;
    }
    lib_c_printf("AUX:PORT:OK\n");
    return 0;
}
