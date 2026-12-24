#include "lib/types/file_interface.h"
#include "../board-at/kbc_fixture_interface.h"
#include "../board-at/controller_fixture_interface.h"
#include "../board-at/support/state_fixture_interface.h"
#include "pic_fixture.h"
#include "kbc_irq_fixture.h"
#include "kbc_controller_fixture.h"


static lib_u8 nxvm_hardware_test_board_base_kbc_read_byte(x86_core_base_machine_context *port, lib_u16 port_id)
{
    return (lib_u8)nxvm_hardware_test_board_at_kbc_port_read(port, port_id);
}

static void nxvm_hardware_test_board_base_count_reset_pulse(void *context)
{
    ++*(lib_u32 *)context;
}

static void nxvm_hardware_test_board_base_signal_a20(void *context, lib_bool enabled)
{
    *(lib_bool *)context = enabled;
}


void nxvm_hardware_test_board_base_kbc_initialize_pic(x86_core_base_machine_context *port)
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

static lib_i32 nxvm_hardware_test_board_base_kbc_original_at_reply_irq(void)
{
    static const lib_u8 commands[] = {0x20u, 0xabu, 0xc0u, 0xd0u, 0xe0u, 0xaau};
    static const lib_u8 replies[] = {0x41u, 0u, 0x80u, 1u, 0u, 0x55u};
    nxvm_hardware_board_at_kbc *kbc = LIB_NULL;
    nxvm_hardware_test_board_base_kbc_irq_wiring irq = {0};
    nxvm_hardware_board_base_pic_bus *master = LIB_NULL, *slave = LIB_NULL;
    x86_core_base_machine_context *machine = nxvm_hardware_test_board_at_kbc_create_executor();
    lib_i32 failed = 0;
    nxvm_hardware_board_base_pic_initialize(&master, &slave, machine, NXVM_HARDWARE_BOARD_BASE_PIC_TOPOLOGY_CASCADED);
    lib_test_assert(nxvm_hardware_board_at_kbc_create(machine, &kbc) == LIB_STATUS_OK);
    failed |= nxvm_hardware_test_board_base_kbc_bind_irq(&irq, master, slave) != LIB_STATUS_OK;
    nxvm_hardware_board_at_kbc_bind_core_services(kbc, nxvm_hardware_test_board_base_kbc_irq_output, &irq,
        LIB_NULL, LIB_NULL, LIB_NULL, LIB_NULL, LIB_FALSE);
    nxvm_hardware_test_board_base_kbc_initialize_pic(machine);
    for (lib_size index = 0u; index < sizeof(commands); ++index) {
        nxvm_hardware_test_board_at_kbc_port_write(machine, 0x64u, commands[index]);
        nxvm_hardware_board_base_pic_refresh(master, slave);
        failed |= !nxvm_hardware_board_base_pic_irq_source_is_asserted(irq.keyboard) ||
            nxvm_hardware_board_base_pic_irq_source_is_asserted(irq.auxiliary);
        failed |= nxvm_hardware_board_base_pic_get_interrupt(master, slave) != 0x09u;
        failed |= nxvm_hardware_test_board_base_kbc_read_byte(machine, 0x60u) != replies[index] ||
            nxvm_hardware_board_base_pic_irq_source_is_asserted(irq.keyboard);
        nxvm_hardware_test_board_at_kbc_port_write(machine, 0x20u, 0x20u);
    }
    nxvm_hardware_board_at_kbc_destroy(kbc);
    nxvm_hardware_board_base_pic_finalize(master, slave);
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 nxvm_hardware_test_board_base_kbc_mixed_fifo_lifecycle(void)
{
    nxvm_hardware_board_at_kbc *kbc = LIB_NULL;
    nxvm_hardware_test_board_base_kbc_irq_wiring irq = {0};
    nxvm_hardware_board_base_pic_bus *pic_master = LIB_NULL;
    nxvm_hardware_board_base_pic_bus *pic_slave = LIB_NULL;
    x86_core_base_machine_context *machine = nxvm_hardware_test_board_at_kbc_create_executor();
    x86_core_base_machine_context *port = machine;
    lib_i32 failed = 0;

    nxvm_hardware_board_base_pic_initialize(&pic_master, &pic_slave, machine, NXVM_HARDWARE_BOARD_BASE_PIC_TOPOLOGY_CASCADED);
    lib_test_assert(nxvm_hardware_board_at_kbc_create(machine, &kbc) == LIB_STATUS_OK);
    failed |= nxvm_hardware_test_board_base_kbc_bind_irq(&irq, pic_master, pic_slave) != LIB_STATUS_OK;
    nxvm_hardware_board_at_kbc_bind_core_services(kbc, nxvm_hardware_test_board_base_kbc_irq_output, &irq,
        LIB_NULL, LIB_NULL, LIB_NULL, LIB_NULL, LIB_TRUE);
    nxvm_hardware_test_board_at_kbc_ready(port);
    nxvm_hardware_test_board_base_kbc_initialize_pic(port);

    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0xd4u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0xf4u);
    nxvm_hardware_board_base_pic_refresh(pic_master, pic_slave);
    failed |= nxvm_hardware_board_base_pic_get_interrupt(pic_master, pic_slave) != 0x74u ||
        nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xfau;
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x00a0u, 0x20u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0020u, 0x20u);

    failed |= nxvm_hardware_board_at_kbc_submit_native_byte(kbc, 0x1eu) != LIB_STATUS_OK ||
        nxvm_hardware_board_at_kbc_submit_aux_report(kbc, 1, 1, 0x01u) != LIB_STATUS_OK;
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0x20u);
    nxvm_hardware_board_base_pic_refresh(pic_master, pic_slave);
    failed |= nxvm_hardware_board_base_pic_get_interrupt(pic_master, pic_slave) != 0x09u ||
        nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0x03u;
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0020u, 0x20u);
    nxvm_hardware_board_base_pic_refresh(pic_master, pic_slave);
    failed |= nxvm_hardware_board_base_pic_get_interrupt(pic_master, pic_slave) != 0x74u ||
        nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0x09u;
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x00a0u, 0x20u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0020u, 0x20u);
    failed |= !nxvm_hardware_board_base_pic_irq_source_is_asserted(irq.auxiliary) ||
        nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0x01u ||
        !nxvm_hardware_board_base_pic_irq_source_is_asserted(irq.auxiliary) ||
        nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0x01u ||
        nxvm_hardware_board_base_pic_irq_source_is_asserted(irq.keyboard) || nxvm_hardware_board_base_pic_irq_source_is_asserted(irq.auxiliary) ||
        (nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0064u) & NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_AUX) != 0u ||
        nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0x43u;

    nxvm_hardware_board_at_kbc_set_command_response_timing(kbc, 2u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0x20u);
    failed |= nxvm_hardware_board_at_kbc_submit_native_byte(kbc, 0x1eu) != LIB_STATUS_OK;
    nxvm_hardware_board_at_kbc_advance(kbc, 2u);
    nxvm_hardware_board_base_pic_refresh(pic_master, pic_slave);
    failed |= nxvm_hardware_board_base_pic_get_interrupt(pic_master, pic_slave) != 0x09u ||
        nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0x03u;
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0020u, 0x20u);
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0x43u;
    nxvm_hardware_board_at_kbc_set_command_response_timing(kbc, 0u);

    failed |= nxvm_hardware_board_at_kbc_submit_aux_report(kbc, 2, 2, 0u) != LIB_STATUS_OK;
    nxvm_hardware_board_at_kbc_reset(kbc);
    failed |= (nxvm_hardware_test_board_base_kbc_read_byte(port, 0x64u) & NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_OBF) != 0u || nxvm_hardware_board_base_pic_irq_source_is_asserted(irq.keyboard) ||
        nxvm_hardware_board_base_pic_irq_source_is_asserted(irq.auxiliary) ||
        !nxvm_hardware_test_board_at_support_kbc_aux_enabled(kbc) || !nxvm_hardware_test_board_at_kbc_signals(kbc).scanning;
    failed |= nxvm_hardware_board_at_kbc_submit_native_byte(kbc, 0x1eu) != LIB_STATUS_OK ||
        !nxvm_hardware_board_base_pic_irq_source_is_asserted(irq.keyboard);
    nxvm_hardware_board_at_kbc_destroy(kbc);
    failed |= nxvm_hardware_board_base_pic_irq_source_is_asserted(irq.keyboard) || nxvm_hardware_board_base_pic_irq_source_is_asserted(irq.auxiliary);

    nxvm_hardware_board_base_pic_finalize(pic_master, pic_slave);
    x86_core_base_machine_destroy(port);
    return failed;
}

static lib_i32 nxvm_hardware_test_board_base_kbc_set2_translation(void)
{
    static const lib_u8 function_set2[] = { 0x05u, 0x06u, 0x04u,
        0x0cu, 0x03u, 0x0bu, 0x83u, 0x0au, 0x01u, 0x09u, 0x78u, 0x07u };
    static const lib_u8 function_set1[] = { 0x3bu, 0x3cu, 0x3du,
        0x3eu, 0x3fu, 0x40u, 0x41u, 0x42u, 0x43u, 0x44u, 0x57u, 0x58u };
    static const lib_u8 pause_set2[] = { 0xe1u, 0x14u, 0x77u,
        0xe1u, 0xf0u, 0x14u, 0xf0u, 0x77u };
    static const lib_u8 pause_set1[] = { 0xe1u, 0x1du, 0x45u,
        0xe1u, 0x9du, 0xc5u };
    nxvm_hardware_board_at_kbc *kbc = LIB_NULL;
    x86_core_base_machine_context *port;
    lib_u8 index;
    lib_i32 failed = 0;

    port = nxvm_hardware_test_board_at_kbc_create(&kbc);
    nxvm_hardware_test_board_at_kbc_without_aux(kbc);
    nxvm_hardware_board_at_kbc_reset(kbc);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x64u, 0x20u);
    failed |= (nxvm_hardware_test_board_base_kbc_read_byte(port, 0x60u) & NXVM_HARDWARE_TEST_BOARD_AT_KBC_COMMAND_DISABLE_AUX) != 0u ||
        nxvm_hardware_board_at_kbc_submit_native_byte(kbc, 0x05u) != LIB_STATUS_OK ||
        nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0x3bu;
    for (index = 0u; index < sizeof(function_set2); ++index) {
        failed |= nxvm_hardware_board_at_kbc_submit_native_byte(kbc, function_set2[index]) !=
                LIB_STATUS_OK ||
            nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != function_set1[index];
    }
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0x60u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0x01u);
    failed |= nxvm_hardware_board_at_kbc_submit_native_byte(kbc, 0x1cu) != LIB_STATUS_OK ||
        nxvm_hardware_board_at_kbc_submit_native_byte(kbc, 0xf0u) != LIB_STATUS_OK ||
        nxvm_hardware_board_at_kbc_submit_native_byte(kbc, 0x1cu) != LIB_STATUS_OK ||
        nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0x1cu ||
        nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xf0u ||
        nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0x1cu;
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0x60u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0x41u);
    failed |= nxvm_hardware_board_at_kbc_submit_native_byte(kbc, 0x1cu) != LIB_STATUS_OK ||
        nxvm_hardware_board_at_kbc_submit_native_byte(kbc, 0xf0u) != LIB_STATUS_OK ||
        nxvm_hardware_board_at_kbc_submit_native_byte(kbc, 0x1cu) != LIB_STATUS_OK ||
        nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0x1eu ||
        nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0x9eu;
    failed |= nxvm_hardware_board_at_kbc_submit_native_byte(kbc, 0xe0u) != LIB_STATUS_OK ||
        nxvm_hardware_board_at_kbc_submit_native_byte(kbc, 0x75u) != LIB_STATUS_OK ||
        nxvm_hardware_board_at_kbc_submit_native_byte(kbc, 0xe0u) != LIB_STATUS_OK ||
        nxvm_hardware_board_at_kbc_submit_native_byte(kbc, 0xf0u) != LIB_STATUS_OK ||
        nxvm_hardware_board_at_kbc_submit_native_byte(kbc, 0x75u) != LIB_STATUS_OK ||
        nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xe0u ||
        nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0x48u ||
        nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xe0u ||
        nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xc8u;
    for (index = 0u; index < sizeof(pause_set2); ++index) {
        failed |= nxvm_hardware_board_at_kbc_submit_native_byte(kbc, pause_set2[index]) !=
            LIB_STATUS_OK;
    }
    for (index = 0u; index < sizeof(pause_set1); ++index) {
        failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != pause_set1[index];
    }
    nxvm_hardware_board_at_kbc_destroy(kbc);
    x86_core_base_machine_destroy(port);
    return failed;
}


static lib_i32 nxvm_hardware_test_board_base_kbc_set2_break_cancels_typematic(void)
{
    static const lib_u8 make_b[] = { 0x32u };
    static const lib_u8 break_b[] = { 0xf0u, 0x32u };
    static const lib_u8 break_return[] = { 0xf0u, 0x5au };
    nxvm_hardware_board_at_kbc *kbc = LIB_NULL;
    x86_core_base_machine_context *port;
    lib_i32 failed = 0;

    port = nxvm_hardware_test_board_at_kbc_create(&kbc);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0x60u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0x41u);
    nxvm_hardware_board_at_kbc_set_typematic_timing(kbc, 1u, 1u);
    nxvm_hardware_board_at_kbc_set_serial_delivery_timing(kbc, 2u);
    failed |= nxvm_hardware_board_at_kbc_submit_native_bytes(kbc, make_b,
        sizeof(make_b)) != LIB_STATUS_OK || !nxvm_hardware_test_board_at_kbc_has_repeat(kbc);
    failed |= nxvm_hardware_board_at_kbc_submit_native_bytes(kbc, break_b,
        sizeof(break_b)) != LIB_STATUS_OK || nxvm_hardware_test_board_at_kbc_has_repeat(kbc);
    nxvm_hardware_board_at_kbc_advance(kbc, 2u);
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0x30u;
    nxvm_hardware_board_at_kbc_advance(kbc, 2u);
    nxvm_hardware_board_at_kbc_advance(kbc, 2u);
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xb0u ||
        nxvm_hardware_test_board_at_kbc_has_repeat(kbc);
    failed |= nxvm_hardware_board_at_kbc_submit_native_bytes(kbc, break_return,
        sizeof(break_return)) != LIB_STATUS_OK || nxvm_hardware_test_board_at_kbc_has_repeat(kbc);
    if (nxvm_hardware_test_board_at_kbc_has_repeat(kbc))
        lib_c_fprintf(lib_c_stderr, "KBC unmatched Return break incorrectly started typematic\n");
    failed |= nxvm_hardware_board_at_kbc_submit_native_bytes(kbc, make_b,
        sizeof(make_b)) != LIB_STATUS_OK || !nxvm_hardware_test_board_at_kbc_has_repeat(kbc);
    failed |= nxvm_hardware_board_at_kbc_submit_native_byte(kbc, 0xf0u) != LIB_STATUS_OK ||
        nxvm_hardware_board_at_kbc_submit_native_byte(kbc, 0x5au) != LIB_STATUS_OK ||
        !nxvm_hardware_test_board_at_kbc_has_repeat(kbc);
    {
        lib_u8 repeated = 0u;
        failed |= !nxvm_hardware_test_board_at_kbc_repeat_byte(kbc, &repeated) || repeated != 0x32u;
    }
    failed |= nxvm_hardware_board_at_kbc_submit_native_bytes(kbc, break_b,
        sizeof(break_b)) != LIB_STATUS_OK || nxvm_hardware_test_board_at_kbc_has_repeat(kbc);
    nxvm_hardware_board_at_kbc_destroy(kbc);
    x86_core_base_machine_destroy(port);
    return failed;
}

static lib_i32 nxvm_hardware_test_board_base_kbc_self_test_flushes_keyboard_output(void)
{
    nxvm_hardware_board_at_kbc *kbc = LIB_NULL;
    x86_core_base_machine_context *port;
    lib_i32 failed = 0;

    port = nxvm_hardware_test_board_at_kbc_create(&kbc);
    failed |= nxvm_hardware_board_at_kbc_submit_native_byte(kbc, 0x1eu) != LIB_STATUS_OK ||
        (nxvm_hardware_test_board_base_kbc_read_byte(port, 0x64u) & NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_OBF) == 0u;
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0xaau);
    failed |= (nxvm_hardware_test_board_base_kbc_read_byte(port, 0x64u) & NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_OBF) == 0u ||
        nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0x55u;
    nxvm_hardware_board_at_kbc_destroy(kbc);
    x86_core_base_machine_destroy(port);
    return failed;
}

static lib_i32 nxvm_hardware_test_board_base_kbc_bat_on_line_enable(void)
{
    nxvm_hardware_board_at_kbc *kbc = LIB_NULL;
    x86_core_base_machine_context *port;
    lib_i32 failed = 0;

    port = nxvm_hardware_test_board_at_kbc_create(&kbc);
    /* C0h bit 7 is the board keyboard-inhibit switch, not the 8042's
       serial data line.  The 5170's B0h board straps must therefore not
       suppress the command-byte's 45h -> 4Dh release edge. */
    nxvm_hardware_board_at_kbc_set_input_port(kbc, 0xb0u);
    /* The 5170 can release only the serial-line override (45h -> 4Dh); its
       keyboard-disable bit need not change.  The clock/data enable edge, not
       a BIOS special case, releases BAT. */
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0x60u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0x45u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0x60u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0x4du);
    failed |= (nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0064u) & NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_OBF) == 0u;
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xaau;
    nxvm_hardware_board_at_kbc_destroy(kbc);
    x86_core_base_machine_destroy(port);
    return failed;
}

static lib_i32 nxvm_hardware_test_board_base_kbc_controller_enable_is_not_a_second_bat(void)
{
    nxvm_hardware_board_at_kbc *kbc = LIB_NULL;
    x86_core_base_machine_context *port;
    lib_i32 failed = 0;

    port = nxvm_hardware_test_board_at_kbc_create(&kbc);
    nxvm_hardware_board_at_kbc_set_input_port(kbc, 0u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0x60u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0x45u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0x60u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0x4du);
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xaau;
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0xadu);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0xaeu);
    failed |= (nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0064u) & NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_OBF) != 0u;
    nxvm_hardware_board_at_kbc_destroy(kbc);
    x86_core_base_machine_destroy(port);
    return failed;
}

static lib_i32 nxvm_hardware_test_board_base_kbc_self_test_enable_releases_bat(void)
{
    nxvm_hardware_board_at_kbc *kbc = LIB_NULL;
    x86_core_base_machine_context *port;
    lib_i32 failed = 0;

    port = nxvm_hardware_test_board_at_kbc_create(&kbc);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0xaau);
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0x55u;
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0xaeu);
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xaau;
    nxvm_hardware_board_at_kbc_destroy(kbc);
    x86_core_base_machine_destroy(port);
    return failed;
}

/* A BIOS may reset the keyboard while its serial line is inhibited, consume
 * FFh's FAh/AAh pair, and only then issue AEh.  The latter is an interface
 * release, not a second device power-on. */
static lib_i32 nxvm_hardware_test_board_base_kbc_reset_then_enable_has_one_bat(void)
{
    nxvm_hardware_board_at_kbc *kbc = LIB_NULL;
    x86_core_base_machine_context *port;
    lib_i32 failed = 0;

    port = nxvm_hardware_test_board_at_kbc_create(&kbc);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0x60u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0x7du);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0xffu);
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xfau ||
        nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xaau;
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0xaeu);
    failed |= (nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0064u) & NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_OBF) != 0u;
    nxvm_hardware_board_at_kbc_destroy(kbc);
    x86_core_base_machine_destroy(port);
    return failed;
}

/* IBM 5170 Rev-3 POST has one continuous 8042 contract: controller self-test
 * inhibits the keyboard; the later 5Dh -> 4Dh command-byte edge supplies the
 * power-on BAT; the fallback keyboard reset then has to leave ABh's interface
 * result unpolluted.  Keep the ROM-visible ordering in one test rather than
 * proving the pieces independently. */
static lib_i32 nxvm_hardware_test_board_base_kbc_ibm_5170_post_contract(void)
{
    nxvm_hardware_board_at_kbc *kbc = LIB_NULL;
    x86_core_base_machine_context *port;
    lib_i32 failed = 0;

    port = nxvm_hardware_test_board_at_kbc_create(&kbc);
    nxvm_hardware_test_board_at_kbc_without_aux(kbc);
    nxvm_hardware_board_at_kbc_reset(kbc);
    nxvm_hardware_board_at_kbc_set_input_port(kbc, 0xb0u);
    nxvm_hardware_board_at_kbc_set_command_response_status_polls(kbc, 1u);

    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0xaau);
    failed |= (nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0064u) & NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_OBF) != 0u ||
        (nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0064u) & NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_OBF) == 0u ||
        nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0x55u;
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0x60u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0x5du);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0x60u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0x4du);
    failed |= nxvm_hardware_board_at_kbc_submit_native_byte(kbc, 0x1eu) != LIB_STATUS_OK ||
        nxvm_hardware_board_at_kbc_submit_native_byte(kbc, 0xf0u) != LIB_STATUS_OK ||
        nxvm_hardware_board_at_kbc_submit_native_byte(kbc, 0x1eu) != LIB_STATUS_OK ||
        nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xaau;

    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0xadu);
    (void)nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0xe0u);
    failed |= (nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0064u) & NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_OBF) != 0u ||
        (nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0064u) & NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_OBF) == 0u ||
        nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0u;

    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0xffu);
    failed |= (nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0064u) & NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_OBF) != 0u ||
        nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xfau ||
        nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xaau;
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0xabu);
    failed |= (nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0064u) & NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_OBF) != 0u ||
        (nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0064u) & NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_OBF) == 0u ||
        nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0u;

    nxvm_hardware_board_at_kbc_destroy(kbc);
    x86_core_base_machine_destroy(port);
    return failed;
}

/* Automatic repeats must obey the same single-byte output and inhibit
 * boundary as externally supplied scan bytes. */
static lib_i32 nxvm_hardware_test_board_base_kbc_typematic_output_boundary(void)
{
    nxvm_hardware_board_at_kbc *kbc = LIB_NULL;
    x86_core_base_machine_context *port;
    lib_i32 failed;
    lib_u8 lines, ack, interface_result;

    port = nxvm_hardware_test_board_at_kbc_create(&kbc);
    nxvm_hardware_board_at_kbc_set_typematic_timing(kbc, 1u, 1u);
    failed = nxvm_hardware_board_at_kbc_submit_native_byte(kbc, 0x1cu) != LIB_STATUS_OK;
    nxvm_hardware_board_at_kbc_advance(kbc, 4u);
    failed |= (nxvm_hardware_test_board_base_kbc_read_byte(port, 0x64u) & NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_OBF) == 0u;
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0xadu);
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x60u) != 0x1eu;
    failed |= (nxvm_hardware_test_board_base_kbc_read_byte(port, 0x64u) & NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_OBF) != 0u;
    nxvm_hardware_board_at_kbc_advance(kbc, 5u);
    failed |= (nxvm_hardware_test_board_base_kbc_read_byte(port, 0x64u) & NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_OBF) != 0u;
    /* Diagnostic replay of the ROM's flush / E0h / FFh / ABh ordering.
     * This isolates controller state; it is not a full-ROM reproduction. */
    nxvm_hardware_board_at_kbc_set_command_response_status_polls(kbc, 1u);
    (void)nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0xe0u);
    (void)nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0064u);
    lines = nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0xffu);
    if ((nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0064u) & NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_OBF) != 0u)
        (void)nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u);
    (void)nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0064u);
    ack = nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u);
    if (ack == 0xfau)
        failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xaau;
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0xabu);
    (void)nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0064u);
    interface_result = nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u);
    failed |= lines != 0u || ack != 0xfau || interface_result != 0u;
    if (failed) lib_c_fprintf(lib_c_stderr, "KBC output/inhibit replay: E0=%02X FF=%02X AB=%02X\n",
        (unsigned int)lines, (unsigned int)ack, (unsigned int)interface_result);
    nxvm_hardware_board_at_kbc_destroy(kbc);
    x86_core_base_machine_destroy(port);
    return failed;
}

lib_i32 main(void)
{
    nxvm_hardware_board_at_kbc *kbc = LIB_NULL;
    nxvm_hardware_test_board_base_kbc_irq_wiring irq = {0};
    nxvm_hardware_board_base_pic_bus *pic_master = LIB_NULL;
    nxvm_hardware_board_base_pic_bus *pic_slave = LIB_NULL;
    lib_bool a20_enabled = LIB_FALSE;
    lib_u32 reset_pulses = 0u;
    x86_core_base_machine_context *machine = nxvm_hardware_test_board_at_kbc_create_executor();
    x86_core_base_machine_context *port = machine;
    lib_i32 failed = 0;
    lib_i32 mixed_failed;
    lib_i32 translation_failed;
    lib_i32 self_test_flush_failed;
    lib_i32 typematic_break_failed;
    lib_i32 line_bat_failed;
    lib_i32 controller_enable_bat_failed;
    lib_i32 self_test_enable_bat_failed;
    lib_i32 reset_enable_bat_failed;
    lib_i32 ibm_5170_post_contract_failed;
    lib_i32 cpu_reset_irq1_failed;
    lib_u8 index;

    nxvm_hardware_board_base_pic_initialize(&pic_master, &pic_slave, machine, NXVM_HARDWARE_BOARD_BASE_PIC_TOPOLOGY_CASCADED);
    lib_test_assert(nxvm_hardware_board_at_kbc_create(machine, &kbc) == LIB_STATUS_OK);
    failed |= nxvm_hardware_test_board_base_kbc_bind_irq(&irq, pic_master, pic_slave) != LIB_STATUS_OK;
    nxvm_hardware_board_at_kbc_bind_core_services(kbc, nxvm_hardware_test_board_base_kbc_irq_output, &irq,
        nxvm_hardware_test_board_base_signal_a20, &a20_enabled, nxvm_hardware_test_board_base_count_reset_pulse, &reset_pulses, LIB_TRUE);
    nxvm_hardware_test_board_at_kbc_ready(port);
    nxvm_hardware_test_board_base_kbc_initialize_pic(port);

    mixed_failed = nxvm_hardware_test_board_base_kbc_mixed_fifo_lifecycle();
    failed |= nxvm_hardware_test_board_at_kbc_construction_rollback();
    translation_failed = nxvm_hardware_test_board_base_kbc_set2_translation();
    self_test_flush_failed = nxvm_hardware_test_board_base_kbc_self_test_flushes_keyboard_output();
    typematic_break_failed = nxvm_hardware_test_board_base_kbc_set2_break_cancels_typematic();
    line_bat_failed = nxvm_hardware_test_board_base_kbc_bat_on_line_enable();
    controller_enable_bat_failed = nxvm_hardware_test_board_base_kbc_controller_enable_is_not_a_second_bat();
    self_test_enable_bat_failed = nxvm_hardware_test_board_base_kbc_self_test_enable_releases_bat();
    reset_enable_bat_failed = nxvm_hardware_test_board_base_kbc_reset_then_enable_has_one_bat();
    ibm_5170_post_contract_failed = nxvm_hardware_test_board_base_kbc_ibm_5170_post_contract();
    cpu_reset_irq1_failed = nxvm_hardware_test_board_base_kbc_board_cpu_reset_irq1();
    failed |= mixed_failed;
    failed |= translation_failed;
    failed |= self_test_flush_failed;
    failed |= typematic_break_failed;
    failed |= line_bat_failed;
    failed |= controller_enable_bat_failed;
    failed |= self_test_enable_bat_failed;
    failed |= reset_enable_bat_failed;
    failed |= ibm_5170_post_contract_failed;
    failed |= cpu_reset_irq1_failed;
    failed |= nxvm_hardware_test_board_base_kbc_typematic_output_boundary();
    failed |= nxvm_hardware_test_board_base_kbc_original_at_reply_irq();

    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0064u) != 0x10u;
    nxvm_hardware_board_at_kbc_set_input_port(kbc, 0x80u);
    nxvm_hardware_test_board_at_kbc_set_test_inputs(kbc, 0x03u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0xc0u);
    failed |= (nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0064u) & NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_CD) == 0u;
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0x80u;
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0xe0u);
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0x03u;
    nxvm_hardware_board_at_kbc_set_input_port(kbc, 0u);
    /* The switch changed after E0h output; the sampled status is retained. */
    failed |= (nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0064u) & NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_INHIBIT) == 0u ||
        nxvm_hardware_board_at_kbc_submit_native_byte(kbc, 0x1eu) != LIB_STATUS_INVALID_STATE;
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0x60u);
    failed |= (nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0064u) & NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_CD) == 0u;
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0x09u);
    failed |= (nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0064u) &
        (NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_CD | NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_INHIBIT)) != 0u;
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xaau ||
        nxvm_hardware_board_at_kbc_submit_native_byte(kbc, 0x1eu) != LIB_STATUS_OK;
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0x1eu;
    nxvm_hardware_board_at_kbc_set_input_port(kbc, 0x80u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0x60u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0x47u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0x20u);
    failed |= (nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0064u) & NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_OBF) == 0u;
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0x47u;
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0x60u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0x01u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0x20u);
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0x01u;
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0x60u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0x01u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0x20u);
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0x01u;

    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0xadu);
    failed |= nxvm_hardware_board_at_kbc_submit_native_byte(kbc, 0x1eu) != LIB_STATUS_OK ||
        (nxvm_hardware_test_board_base_pic_read(pic_master, 0x0au) & NXVM_HARDWARE_TEST_BOARD_BASE_VPIC_IRR_IRQ(1u)) != 0u;
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0xaeu);
    nxvm_hardware_board_at_kbc_advance(kbc, 0u);
    failed |= (nxvm_hardware_test_board_base_pic_read(pic_master, 0x0au) & NXVM_HARDWARE_TEST_BOARD_BASE_VPIC_IRR_IRQ(1u)) == 0u;
    failed |= nxvm_hardware_board_base_pic_get_interrupt(pic_master, pic_slave) != 0x09u;
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0x1eu;
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0020u, 0x20u);

    failed |= nxvm_hardware_board_at_kbc_submit_native_byte(kbc, 0x1eu) != LIB_STATUS_OK;
    failed |= nxvm_hardware_board_at_kbc_submit_native_byte(kbc, 0x30u) != LIB_STATUS_OK;
    failed |= nxvm_hardware_board_base_pic_get_interrupt(pic_master, pic_slave) != 0x09u;
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0x1eu;
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0020u, 0x20u);
    failed |= nxvm_hardware_board_base_pic_get_interrupt(pic_master, pic_slave) != 0x09u;
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0x30u;
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0020u, 0x20u);

    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0x60u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0x41u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0xf2u);
    failed |= nxvm_hardware_board_base_pic_get_interrupt(pic_master, pic_slave) != 0x09u;
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xfau ||
        nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xabu ||
        nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0x41u;
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0020u, 0x20u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0x60u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0x01u);

    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0xf2u);
    failed |= nxvm_hardware_board_base_pic_get_interrupt(pic_master, pic_slave) != 0x09u;
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xfau;
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xabu;
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0x83u;
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0020u, 0x20u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0xaau);
    failed |= (nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0064u) & NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_SYS) == 0u ||
        nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0x55u ||
        nxvm_hardware_board_at_kbc_submit_native_byte(kbc, 0x1eu) != LIB_STATUS_OK ||
        (nxvm_hardware_test_board_base_pic_read(pic_master, 0x0au) & NXVM_HARDWARE_TEST_BOARD_BASE_VPIC_IRR_IRQ(1u)) != 0u;
    nxvm_hardware_board_at_kbc_set_command_response_status_polls(kbc, 1u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0xaau);
    failed |= (nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0064u) & NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_OBF) != 0u ||
        (nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0064u) & NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_OBF) == 0u ||
        nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0x55u;
    nxvm_hardware_board_at_kbc_set_command_response_status_polls(kbc, 0u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0xaeu);
    failed |= nxvm_hardware_board_at_kbc_submit_native_byte(kbc, 0x1eu) != LIB_STATUS_OK ||
        (nxvm_hardware_test_board_base_pic_read(pic_master, 0x0au) & NXVM_HARDWARE_TEST_BOARD_BASE_VPIC_IRR_IRQ(1u)) == 0u ||
        nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0x1eu;
    nxvm_hardware_board_at_kbc_set_command_response_status_polls(kbc, 1u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0xffu);
    failed |= (nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0064u) & NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_OBF) != 0u ||
        nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xfau ||
        nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xaau;
    nxvm_hardware_board_at_kbc_set_command_response_status_polls(kbc, 0u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0020u, 0x20u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0xabu);
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0u;

    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0xf0u);
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xfau;
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0x00u);
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xfau;
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) !=
        2u;
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0xf0u);
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xfau;
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0x01u);
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xfau ||
        nxvm_hardware_test_board_at_kbc_signals(kbc).scan_set != 1u;
    failed |= nxvm_hardware_board_at_kbc_submit_native_byte(kbc, 0x1eu) != LIB_STATUS_OK ||
        nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0x1eu;
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0xf0u);
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xfau;
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0x02u);
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xfau ||
        nxvm_hardware_test_board_at_kbc_signals(kbc).scan_set != 2u;

    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0xedu);
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xfau;
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0x07u);
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xfau ||
        nxvm_hardware_test_board_at_kbc_signals(kbc).leds != 0x07u;
    nxvm_hardware_board_at_kbc_set_typematic_timing(kbc, 240u, 48u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0xf3u);
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xfau;
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0x1fu);
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xfau ||
        !nxvm_hardware_test_board_at_kbc_cadence_is(kbc, 120u, 240u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0xf3u);
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xfau;
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0x2cu);
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xfau ||
        !nxvm_hardware_test_board_at_kbc_cadence_is(kbc, 240u, 48u);

    nxvm_hardware_board_at_kbc_set_typematic_timing(kbc, 0u, 0u);
    failed |= nxvm_hardware_board_at_kbc_submit_native_byte(kbc, 0x1eu) != LIB_STATUS_OK;
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0x1eu;
    nxvm_hardware_board_at_kbc_advance(kbc, 1000000u);
    failed |= (nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0064u) & NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_OBF) != 0u;

    nxvm_hardware_board_at_kbc_set_typematic_timing(kbc, 3u, 2u);
    failed |= nxvm_hardware_board_at_kbc_submit_native_byte(kbc, 0x1eu) != LIB_STATUS_OK;
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0x1eu;
    nxvm_hardware_board_at_kbc_advance(kbc, 2u);
    failed |= (nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0064u) & NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_OBF) != 0u;
    nxvm_hardware_board_at_kbc_advance(kbc, 1u);
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0x1eu;
    nxvm_hardware_board_at_kbc_advance(kbc, 2u);
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0x1eu;
    failed |= nxvm_hardware_board_at_kbc_submit_native_byte(kbc, 0xf0u) != LIB_STATUS_OK ||
        nxvm_hardware_board_at_kbc_submit_native_byte(kbc, 0x1eu) != LIB_STATUS_OK;
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xf0u ||
        nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0x1eu;
    nxvm_hardware_board_at_kbc_advance(kbc, 8u);
    failed |= (nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0064u) & NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_OBF) != 0u;

    nxvm_hardware_board_at_kbc_set_command_response_timing(kbc, 2u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0xeeu);
    failed |= (nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0064u) & NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_OBF) != 0u;
    nxvm_hardware_board_at_kbc_advance(kbc, 1u);
    failed |= (nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0064u) & NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_OBF) != 0u;
    nxvm_hardware_board_at_kbc_advance(kbc, 1u);
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xeeu;
    nxvm_hardware_board_at_kbc_set_command_response_timing(kbc, 0u);

    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0xf5u);
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xfau ||
        nxvm_hardware_test_board_at_kbc_signals(kbc).leds != 7u ||
        nxvm_hardware_test_board_at_kbc_signals(kbc).scan_set != 2u ||
        nxvm_hardware_test_board_at_kbc_signals(kbc).scanning || nxvm_hardware_test_board_at_kbc_has_repeat(kbc) ||
        nxvm_hardware_board_at_kbc_submit_native_byte(kbc, 0x1eu) !=
            LIB_STATUS_INVALID_STATE;
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0xf4u);
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xfau ||
        nxvm_hardware_board_at_kbc_submit_native_byte(kbc, 0x1eu) != LIB_STATUS_OK ||
        nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0x1eu;
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0xf6u);
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xfau ||
        nxvm_hardware_test_board_at_kbc_signals(kbc).leds != 7u ||
        !nxvm_hardware_test_board_at_kbc_signals(kbc).scanning;
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0xfdu);
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xfau ||
        nxvm_hardware_test_board_at_kbc_signals(kbc).scanning;
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0x1cu);
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xfau ||
        nxvm_hardware_test_board_at_kbc_signals(kbc).scanning;
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0xf4u);
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xfau ||
        !nxvm_hardware_test_board_at_kbc_signals(kbc).scanning ||
        nxvm_hardware_test_board_at_kbc_signals(kbc).leds != 7u ||
        !nxvm_hardware_test_board_at_kbc_cadence_is(kbc, 3u, 2u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0xfeu);
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xfau;
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0xffu);
    failed |= !nxvm_hardware_test_board_at_kbc_signals(kbc).bat_ready || (nxvm_hardware_test_board_base_kbc_read_byte(port, 0x64u) & NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_OBF) == 0u ||
        nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xfau ||
        nxvm_hardware_test_board_at_kbc_signals(kbc).bat_ready || (nxvm_hardware_test_board_base_kbc_read_byte(port, 0x64u) & NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_OBF) == 0u ||
        !nxvm_hardware_board_base_pic_irq_source_is_asserted(irq.keyboard) ||
        (nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0064u) & NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_OBF) == 0u ||
        nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xaau ||
        nxvm_hardware_test_board_at_kbc_signals(kbc).scan_set != 2u;
    nxvm_hardware_board_at_kbc_set_command_response_timing(kbc, 2u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0xffu);
    failed |= (nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0064u) & NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_OBF) != 0u;
    nxvm_hardware_board_at_kbc_advance(kbc, 2u);
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xfau ||
        nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xaau;
    nxvm_hardware_board_at_kbc_set_command_response_timing(kbc, 0u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0x00u);
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xfeu;
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0xfeu);
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xaau;
    failed |= nxvm_hardware_board_at_kbc_submit_native_byte(kbc, 0x1eu) != LIB_STATUS_OK ||
        nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0x1eu;
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0xd0u);
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0x01u;
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0xfeu);
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0x1eu;

    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0xd1u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0x03u);
    failed |= !a20_enabled;
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0xd0u);
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0x03u;
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0xffu);
    failed |= reset_pulses != 0u ||
        !a20_enabled;
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0xfeu);
    failed |= reset_pulses != 1u ||
        !a20_enabled;
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0xd0u);
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0x03u;
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0xd1u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0x00u);
    failed |= a20_enabled ||
        reset_pulses != 2u;

    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0xd1u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0x03u);
    nxvm_hardware_board_at_kbc_set_output_pulse_timing(kbc, 32u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0xfdu);
    failed |= a20_enabled || reset_pulses != 2u;
    nxvm_hardware_board_at_kbc_advance(kbc, 31u);
    failed |= a20_enabled;
    nxvm_hardware_board_at_kbc_advance(kbc, 1u);
    failed |= !a20_enabled || reset_pulses != 2u;
    nxvm_hardware_board_at_kbc_set_output_pulse_timing(kbc, 0u);

    nxvm_hardware_board_at_kbc_reset(kbc);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0064u, 0x60u);
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0x07u);
    {
        static const lib_u8 enter_break[] = { 0xf0u, 0x1eu };

        nxvm_hardware_board_at_kbc_set_typematic_timing(kbc, 3u, 2u);
        failed |= nxvm_hardware_board_at_kbc_submit_native_byte(kbc, 0x1eu) != LIB_STATUS_OK ||
            nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0x1eu ||
            !nxvm_hardware_test_board_at_kbc_has_repeat(kbc);
        for (index = 0u; index < 3u; ++index) {
            /* Complete non-typematic makes fill OBF/typeahead without
             * replacing the held key; repeated E0 alone is not a key stream. */
            failed |= nxvm_hardware_board_at_kbc_submit_native_byte(kbc, 0x14u) != LIB_STATUS_OK;
        }
        /* A full physical OBF must not discard a complete Set-2 break;
         * accepting it cancels typematic before the bytes become CPU-visible. */
        failed |= nxvm_hardware_board_at_kbc_submit_native_bytes(kbc, enter_break,
            sizeof(enter_break)) != LIB_STATUS_OK || nxvm_hardware_test_board_at_kbc_has_repeat(kbc);
    }
    /* A command reply behind rapid typeahead remains KBC-owned until the
     * guest drains the one physical output buffer; it is never lost. */
    nxvm_hardware_test_board_at_kbc_port_write(port, 0x0060u, 0xf2u);
    for (index = 0u; index < 3u; ++index) {
        failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0x14u;
        nxvm_hardware_board_at_kbc_advance(kbc, 0u);
    }
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xf0u ||
        nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0x1eu;
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xfau;
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0xabu;
    failed |= nxvm_hardware_test_board_base_kbc_read_byte(port, 0x0060u) != 0x83u;
    failed |= (nxvm_hardware_test_board_base_kbc_read_byte(port, 0x64u) & NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_OBF) != 0u;

    nxvm_hardware_board_at_kbc_destroy(kbc);
    nxvm_hardware_board_base_pic_finalize(pic_master, pic_slave);
    x86_core_base_machine_destroy(port);
    if (failed) {
        lib_c_fprintf(lib_c_stderr,
            "KBC:FAIL:mixed=%d:translation=%d:self-flush=%d:typematic=%d:line-bat=%d:enable-bat=%d:self-enable-bat=%d:reset-enable-bat=%d:ibm-post=%d:cpu-irq1=%d\n",
            mixed_failed, translation_failed, self_test_flush_failed,
            typematic_break_failed, line_bat_failed, controller_enable_bat_failed,
            self_test_enable_bat_failed, reset_enable_bat_failed,
            ibm_5170_post_contract_failed, cpu_reset_irq1_failed);
        return 1;
    }
    lib_c_printf("KBC:OK\n");
    return 0;
}
