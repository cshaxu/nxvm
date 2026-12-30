#include "lib/types/test_interface.h"
#include "pic_fixture.h"
#include "lib/types/scalar_interface.h"
#include "lib/types/file_interface.h"

#include "ibmpc-hardware/board-base/pic_bus_interface.h"
#include "x86-core-base/machine/machine_interface.h"

typedef struct ibmpc_hardware_test_board_base_pic_command_priority_fixture {
    ibmpc_hardware_board_base_pic_bus *master;
    ibmpc_hardware_board_base_pic_bus *slave;
    x86_core_base_machine_context *machine;
} ibmpc_hardware_test_board_base_pic_command_priority_fixture;

static void ibmpc_hardware_test_board_base_pic_command_priority_program(x86_core_base_machine_context *port,
    lib_u8 master_icw1, lib_u8 master_icw3,
    lib_u8 master_icw4, lib_u8 slave_icw1,
    lib_u8 slave_icw3, lib_u8 slave_icw4)
{
    ibmpc_hardware_test_board_base_pic_port_write(port, 0x0020u, master_icw1);
    ibmpc_hardware_test_board_base_pic_port_write(port, 0x0021u, 0x08u);
    if (!ibmpc_hardware_test_board_base_pic_bit_is_set(master_icw1, IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_ICW1_SNGL)) {
        ibmpc_hardware_test_board_base_pic_port_write(port, 0x0021u, master_icw3);
    }
    if (ibmpc_hardware_test_board_base_pic_bit_is_set(master_icw1, IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_ICW1_IC4)) {
        ibmpc_hardware_test_board_base_pic_port_write(port, 0x0021u, master_icw4);
    }
    ibmpc_hardware_test_board_base_pic_port_write(port, 0x00a0u, slave_icw1);
    ibmpc_hardware_test_board_base_pic_port_write(port, 0x00a1u, 0x70u);
    if (!ibmpc_hardware_test_board_base_pic_bit_is_set(slave_icw1, IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_ICW1_SNGL)) {
        ibmpc_hardware_test_board_base_pic_port_write(port, 0x00a1u, slave_icw3);
    }
    if (ibmpc_hardware_test_board_base_pic_bit_is_set(slave_icw1, IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_ICW1_IC4)) {
        ibmpc_hardware_test_board_base_pic_port_write(port, 0x00a1u, slave_icw4);
    }
}

static void ibmpc_hardware_test_board_base_pic_command_priority_initialize(ibmpc_hardware_test_board_base_pic_command_priority_fixture *fixture,
    lib_u8 master_icw4, lib_u8 slave_icw4)
{
    const x86_core_base_machine_executor_config config = {
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386,
        .memory_bytes = (2u * 1024u * 1024u)
    };
    *fixture = (ibmpc_hardware_test_board_base_pic_command_priority_fixture){0};
    if (x86_core_base_machine_neutral_create(&config, &fixture->machine) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_pic_initialize(&fixture->master, &fixture->slave, fixture->machine,
            IBMPC_HARDWARE_BOARD_BASE_PIC_TOPOLOGY_CASCADED) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(fixture->machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(fixture->machine) != LIB_STATUS_OK) {
        ibmpc_hardware_board_base_pic_finalize(fixture->master, fixture->slave);
        x86_core_base_machine_destroy(fixture->machine);
        lib_test_assert(LIB_FALSE);
    }
    ibmpc_hardware_board_base_pic_reset(fixture->master, fixture->slave);
    ibmpc_hardware_test_board_base_pic_command_priority_program(fixture->machine, 0x11u, 0x04u, master_icw4,
        0x11u, 0x02u, slave_icw4);
}

static void ibmpc_hardware_test_board_base_pic_command_priority_finalize(ibmpc_hardware_test_board_base_pic_command_priority_fixture *fixture)
{
    ibmpc_hardware_board_base_pic_finalize(fixture->master, fixture->slave);
    x86_core_base_machine_destroy(fixture->machine);
}

static void ibmpc_hardware_test_board_base_pic_command_priority_raise(ibmpc_hardware_test_board_base_pic_command_priority_fixture *fixture,
    ibmpc_hardware_board_base_pic_irq_source **source, lib_u8 irq)
{
    if (ibmpc_hardware_board_base_pic_irq_source_bind(source, fixture->master, fixture->slave,
            irq) != LIB_STATUS_OK) {
        ibmpc_hardware_test_board_base_pic_command_priority_finalize(fixture);
        lib_test_assert(LIB_FALSE);
    }
    ibmpc_hardware_board_base_pic_irq_source_assert(*source);
}

static lib_i32 ibmpc_hardware_test_board_base_pic_command_priority_test_cascade_selection(void)
{
    ibmpc_hardware_test_board_base_pic_command_priority_fixture fixture;
    ibmpc_hardware_board_base_pic_irq_source *irq3 = LIB_NULL;
    ibmpc_hardware_board_base_pic_irq_source *irq14 = LIB_NULL;
    ibmpc_hardware_board_base_pic_irq_source *irq15 = LIB_NULL;
    lib_i32 failed = 0;

    ibmpc_hardware_test_board_base_pic_command_priority_initialize(&fixture, 0x01u, 0x01u);
    ibmpc_hardware_test_board_base_pic_command_priority_raise(&fixture, &irq14, 14u);
    ibmpc_hardware_board_base_pic_refresh(fixture.master, fixture.slave);
    failed |= ibmpc_hardware_board_base_pic_get_interrupt(fixture.master, fixture.slave) != 0x76u;
    ibmpc_hardware_test_board_base_pic_port_write(fixture.machine, 0x0020u, 0x20u);
    ibmpc_hardware_test_board_base_pic_command_priority_raise(&fixture, &irq15, 15u);
    ibmpc_hardware_test_board_base_pic_command_priority_raise(&fixture, &irq3, 3u);
    ibmpc_hardware_board_base_pic_refresh(fixture.master, fixture.slave);
    failed |= !ibmpc_hardware_board_base_pic_scan_interrupt(fixture.master, fixture.slave) ||
        ibmpc_hardware_board_base_pic_peek_interrupt(fixture.master, fixture.slave) != 0x0bu ||
        ibmpc_hardware_board_base_pic_get_interrupt(fixture.master, fixture.slave) != 0x0bu;
    ibmpc_hardware_test_board_base_pic_port_write(fixture.machine, 0x0020u, 0x20u);
    ibmpc_hardware_test_board_base_pic_port_write(fixture.machine, 0x00a0u, 0x66u);
    ibmpc_hardware_board_base_pic_refresh(fixture.master, fixture.slave);
    failed |= ibmpc_hardware_board_base_pic_get_interrupt(fixture.master, fixture.slave) != 0x77u;
    ibmpc_hardware_test_board_base_pic_port_write(fixture.machine, 0x00a0u, 0x20u);
    ibmpc_hardware_test_board_base_pic_port_write(fixture.machine, 0x0020u, 0x20u);

    ibmpc_hardware_test_board_base_pic_command_priority_finalize(&fixture);
    irq3 = irq14 = irq15 = LIB_NULL;
    ibmpc_hardware_test_board_base_pic_command_priority_initialize(&fixture, 0x01u, 0x01u);
    ibmpc_hardware_test_board_base_pic_command_priority_raise(&fixture, &irq14, 14u);
    ibmpc_hardware_test_board_base_pic_port_write(fixture.machine, 0x00a1u, IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_OCW1_IMR(6u));
    ibmpc_hardware_test_board_base_pic_command_priority_raise(&fixture, &irq3, 3u);
    ibmpc_hardware_board_base_pic_refresh(fixture.master, fixture.slave);
    failed |= ibmpc_hardware_board_base_pic_get_interrupt(fixture.master, fixture.slave) != 0x0bu ||
        ibmpc_hardware_test_board_base_pic_bit_is_set(ibmpc_hardware_test_board_base_pic_read(fixture.master, 0x0bu), IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_ISR_IRQ(2u));
    ibmpc_hardware_test_board_base_pic_port_write(fixture.machine, 0x0020u, 0x20u);
    ibmpc_hardware_test_board_base_pic_command_priority_finalize(&fixture);
    irq3 = irq14 = irq15 = LIB_NULL;
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_pic_command_priority_test_programmed_cascade(void)
{
    ibmpc_hardware_test_board_base_pic_command_priority_fixture fixture;
    ibmpc_hardware_board_base_pic_irq_source *irq14 = LIB_NULL;
    lib_i32 failed = 0;

    ibmpc_hardware_test_board_base_pic_command_priority_initialize(&fixture, 0x01u, 0x01u);
    ibmpc_hardware_test_board_base_pic_command_priority_raise(&fixture, &irq14, 14u);
    ibmpc_hardware_board_base_pic_refresh(fixture.master, fixture.slave);
    failed |= ibmpc_hardware_test_board_base_pic_read(fixture.master, 0x0au) != IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_IRR_IRQ(2u);
    ibmpc_hardware_test_board_base_pic_port_write(fixture.machine, 0x0020u, 0x13u);
    failed |= ibmpc_hardware_test_board_base_pic_read(fixture.master, 0x0au) != 0u ||
        ibmpc_hardware_board_base_pic_get_interrupt(fixture.master, fixture.slave) != 0u;
    ibmpc_hardware_test_board_base_pic_command_priority_finalize(&fixture);
    irq14 = LIB_NULL;

    ibmpc_hardware_test_board_base_pic_command_priority_initialize(&fixture, 0x01u, 0x01u);
    ibmpc_hardware_test_board_base_pic_command_priority_raise(&fixture, &irq14, 14u);
    ibmpc_hardware_board_base_pic_refresh(fixture.master, fixture.slave);
    failed |= ibmpc_hardware_board_base_pic_get_interrupt(fixture.master, fixture.slave) != 0x76u ||
        !ibmpc_hardware_test_board_base_pic_bit_is_set(ibmpc_hardware_test_board_base_pic_read(fixture.master, 0x0bu), IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_ISR_IRQ(2u)) ||
        !ibmpc_hardware_test_board_base_pic_bit_is_set(ibmpc_hardware_test_board_base_pic_read(fixture.slave, 0x0bu), IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_ISR_IRQ(6u));
    ibmpc_hardware_test_board_base_pic_command_priority_finalize(&fixture);
    irq14 = LIB_NULL;

    ibmpc_hardware_test_board_base_pic_command_priority_initialize(&fixture, 0x01u, 0x01u);
    ibmpc_hardware_test_board_base_pic_command_priority_program(fixture.machine, 0x11u, IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_ICW3_S(5u), 0x01u,
        0x11u, 5u, 0x01u);
    ibmpc_hardware_test_board_base_pic_command_priority_raise(&fixture, &irq14, 14u);
    ibmpc_hardware_board_base_pic_refresh(fixture.master, fixture.slave);
    failed |= ibmpc_hardware_test_board_base_pic_read(fixture.master, 0x0au) != IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_IRR_IRQ(5u) ||
        ibmpc_hardware_board_base_pic_peek_interrupt(fixture.master, fixture.slave) != 0x76u ||
        ibmpc_hardware_board_base_pic_get_interrupt(fixture.master, fixture.slave) != 0x76u ||
        !ibmpc_hardware_test_board_base_pic_bit_is_set(ibmpc_hardware_test_board_base_pic_read(fixture.master, 0x0bu), IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_ISR_IRQ(5u)) ||
        !ibmpc_hardware_test_board_base_pic_bit_is_set(ibmpc_hardware_test_board_base_pic_read(fixture.slave, 0x0bu), IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_ISR_IRQ(6u));
    ibmpc_hardware_test_board_base_pic_command_priority_finalize(&fixture);
    irq14 = LIB_NULL;

    ibmpc_hardware_test_board_base_pic_command_priority_initialize(&fixture, 0x01u, 0x01u);
    ibmpc_hardware_test_board_base_pic_command_priority_program(fixture.machine, 0x11u, IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_ICW3_S(4u), 0x01u,
        0x11u, 5u, 0x01u);
    ibmpc_hardware_test_board_base_pic_command_priority_raise(&fixture, &irq14, 14u);
    ibmpc_hardware_board_base_pic_refresh(fixture.master, fixture.slave);
    failed |= ibmpc_hardware_test_board_base_pic_read(fixture.master, 0x0au) != 0u || ibmpc_hardware_board_base_pic_scan_interrupt(
        fixture.master, fixture.slave);
    ibmpc_hardware_test_board_base_pic_command_priority_finalize(&fixture);
    irq14 = LIB_NULL;

    ibmpc_hardware_test_board_base_pic_command_priority_initialize(&fixture, 0x01u, 0x01u);
    ibmpc_hardware_test_board_base_pic_command_priority_program(fixture.machine, 0x13u, 0u, 0x01u,
        0x11u, 2u, 0x01u);
    ibmpc_hardware_test_board_base_pic_command_priority_raise(&fixture, &irq14, 14u);
    ibmpc_hardware_board_base_pic_refresh(fixture.master, fixture.slave);
    failed |= ibmpc_hardware_test_board_base_pic_read(fixture.master, 0x0au) != 0u || ibmpc_hardware_board_base_pic_scan_interrupt(
        fixture.master, fixture.slave);
    ibmpc_hardware_test_board_base_pic_port_write(fixture.machine, 0x0020u, 0x13u);
    failed |= ibmpc_hardware_test_board_base_pic_read(fixture.master, 0x0au) != 0u ||
        ibmpc_hardware_board_base_pic_get_interrupt(fixture.master, fixture.slave) != 0u;
    ibmpc_hardware_test_board_base_pic_command_priority_finalize(&fixture);
    irq14 = LIB_NULL;
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_pic_command_priority_test_immediate_cascade(void)
{
    ibmpc_hardware_test_board_base_pic_command_priority_fixture fixture;
    ibmpc_hardware_board_base_pic_irq_source *irq14 = LIB_NULL;
    lib_i32 failed = 0;

    ibmpc_hardware_test_board_base_pic_command_priority_initialize(&fixture, 0x01u, 0x01u);
    ibmpc_hardware_test_board_base_pic_command_priority_raise(&fixture, &irq14, 14u);
    failed |= ibmpc_hardware_test_board_base_pic_read(fixture.master, 0x0au) != IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_IRR_IRQ(2u) ||
        !ibmpc_hardware_board_base_pic_scan_interrupt(fixture.master, fixture.slave);
    ibmpc_hardware_test_board_base_pic_port_write(fixture.machine, 0x00a1u, IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_OCW1_IMR(6u));
    failed |= ibmpc_hardware_test_board_base_pic_read(fixture.master, 0x0au) != 0u ||
        ibmpc_hardware_board_base_pic_scan_interrupt(fixture.master, fixture.slave);
    ibmpc_hardware_test_board_base_pic_port_write(fixture.machine, 0x00a1u, 0u);
    failed |= ibmpc_hardware_test_board_base_pic_read(fixture.master, 0x0au) != IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_IRR_IRQ(2u) ||
        !ibmpc_hardware_board_base_pic_scan_interrupt(fixture.master, fixture.slave);
    ibmpc_hardware_board_base_pic_reset(fixture.master, fixture.slave);
    failed |= ibmpc_hardware_test_board_base_pic_read(fixture.master, 0x0au) != 0u ||
        ibmpc_hardware_test_board_base_pic_read(fixture.slave, 0x0au) != 0u;
    ibmpc_hardware_test_board_base_pic_command_priority_finalize(&fixture);
    irq14 = LIB_NULL;

    ibmpc_hardware_test_board_base_pic_command_priority_initialize(&fixture, 0x01u, 0x01u);
    ibmpc_hardware_test_board_base_pic_command_priority_program(fixture.machine, 0x19u, 0x04u, 0x01u,
        0x19u, 0x02u, 0x01u);
    if (ibmpc_hardware_board_base_pic_irq_source_bind(&irq14, fixture.master, fixture.slave,
            14u) != LIB_STATUS_OK) {
        ibmpc_hardware_test_board_base_pic_command_priority_finalize(&fixture);
        return 1;
    }
    ibmpc_hardware_board_base_pic_irq_source_assert(irq14);
    failed |= ibmpc_hardware_test_board_base_pic_read(fixture.master, 0x0au) != IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_IRR_IRQ(2u);
    ibmpc_hardware_board_base_pic_irq_source_deassert(irq14);
    failed |= ibmpc_hardware_test_board_base_pic_read(fixture.master, 0x0au) != 0u ||
        ibmpc_hardware_board_base_pic_scan_interrupt(fixture.master, fixture.slave);
    ibmpc_hardware_test_board_base_pic_command_priority_finalize(&fixture);
    irq14 = LIB_NULL;
    return failed;
}

lib_i32 main(void)
{
    lib_i32 failed = 0;

    failed |= ibmpc_hardware_test_board_base_pic_command_priority_test_cascade_selection();
    failed |= ibmpc_hardware_test_board_base_pic_command_priority_test_programmed_cascade();
    failed |= ibmpc_hardware_test_board_base_pic_command_priority_test_immediate_cascade();
    if (failed != 0) return 1;
    lib_c_printf("PIC-COMMAND-PRIORITY:OK\n");
    return 0;
}
