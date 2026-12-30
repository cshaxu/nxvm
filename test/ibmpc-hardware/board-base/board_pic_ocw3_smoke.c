#include "lib/types/test_interface.h"
#include "pic_fixture.h"
#include "lib/types/scalar_interface.h"
#include "lib/types/file_interface.h"

#include "ibmpc-hardware/board-base/pic_bus_interface.h"
#include "x86-core-base/machine/machine_interface.h"

typedef struct ibmpc_hardware_test_board_base_pic_ocw3_fixture {
    ibmpc_hardware_board_base_pic_bus *master;
    ibmpc_hardware_board_base_pic_bus *slave;
    x86_core_base_machine_context *machine;
} ibmpc_hardware_test_board_base_pic_ocw3_fixture;

static void ibmpc_hardware_test_board_base_pic_ocw3_initialize(ibmpc_hardware_test_board_base_pic_ocw3_fixture *fixture,
    lib_u8 master_icw4)
{
    const x86_core_base_machine_executor_config config = {
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386,
        .memory_bytes = (2u * 1024u * 1024u)
    };
    *fixture = (ibmpc_hardware_test_board_base_pic_ocw3_fixture){0};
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
    ibmpc_hardware_test_board_base_pic_port_write(fixture->machine, 0x0020u, 0x11u);
    ibmpc_hardware_test_board_base_pic_port_write(fixture->machine, 0x0021u, 0x08u);
    ibmpc_hardware_test_board_base_pic_port_write(fixture->machine, 0x0021u, 0x04u);
    ibmpc_hardware_test_board_base_pic_port_write(fixture->machine, 0x0021u, master_icw4);
    ibmpc_hardware_test_board_base_pic_port_write(fixture->machine, 0x00a0u, 0x11u);
    ibmpc_hardware_test_board_base_pic_port_write(fixture->machine, 0x00a1u, 0x70u);
    ibmpc_hardware_test_board_base_pic_port_write(fixture->machine, 0x00a1u, 0x02u);
    ibmpc_hardware_test_board_base_pic_port_write(fixture->machine, 0x00a1u, 0x01u);
}

static void ibmpc_hardware_test_board_base_pic_ocw3_finalize(ibmpc_hardware_test_board_base_pic_ocw3_fixture *fixture)
{
    ibmpc_hardware_board_base_pic_finalize(fixture->master, fixture->slave);
    x86_core_base_machine_destroy(fixture->machine);
}

static void ibmpc_hardware_test_board_base_pic_ocw3_raise(ibmpc_hardware_test_board_base_pic_ocw3_fixture *fixture,
    ibmpc_hardware_board_base_pic_irq_source **source, lib_u8 irq)
{
    if (ibmpc_hardware_board_base_pic_irq_source_bind(source, fixture->master, fixture->slave,
            irq) != LIB_STATUS_OK) {
        ibmpc_hardware_test_board_base_pic_ocw3_finalize(fixture);
        lib_test_assert(LIB_FALSE);
    }
    ibmpc_hardware_board_base_pic_irq_source_assert(*source);
}

static lib_i32 ibmpc_hardware_test_board_base_pic_ocw3_test_read_and_poll(void)
{
    ibmpc_hardware_test_board_base_pic_ocw3_fixture fixture;
    ibmpc_hardware_board_base_pic_irq_source *irq4 = LIB_NULL;
    ibmpc_hardware_board_base_pic_irq_source *irq5 = LIB_NULL;
    ibmpc_hardware_board_base_pic_irq_source *irq14 = LIB_NULL;
    lib_i32 failed = 0;

    ibmpc_hardware_test_board_base_pic_ocw3_initialize(&fixture, 0x01u);
    ibmpc_hardware_test_board_base_pic_ocw3_raise(&fixture, &irq4, 4u);
    failed |= ibmpc_hardware_test_board_base_pic_port_read(fixture.machine, 0x0020u) != IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_IRR_IRQ(4u);
    ibmpc_hardware_test_board_base_pic_port_write(fixture.machine, 0x0020u, 0x0cu);
    failed |= ibmpc_hardware_test_board_base_pic_port_read(fixture.machine, 0x0020u) !=
        (IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_POLL_I | 4u) || ibmpc_hardware_test_board_base_pic_read(fixture.master, 0x0au) != 0u ||
        ibmpc_hardware_test_board_base_pic_read(fixture.master, 0x0bu) != IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_ISR_IRQ(4u);
    failed |= ibmpc_hardware_test_board_base_pic_port_read(fixture.machine, 0x0020u) != 0u;
    ibmpc_hardware_test_board_base_pic_port_write(fixture.machine, 0x0020u, 0x0bu);
    failed |= ibmpc_hardware_test_board_base_pic_port_read(fixture.machine, 0x0020u) != IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_ISR_IRQ(4u) ||
        ibmpc_hardware_test_board_base_pic_port_read(fixture.machine, 0x0020u) != IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_ISR_IRQ(4u);
    ibmpc_hardware_test_board_base_pic_port_write(fixture.machine, 0x0020u, 0x20u);
    ibmpc_hardware_test_board_base_pic_port_write(fixture.machine, 0x0020u, 0x0cu);
    failed |= ibmpc_hardware_test_board_base_pic_port_read(fixture.machine, 0x0020u) != 0u;

    ibmpc_hardware_test_board_base_pic_ocw3_finalize(&fixture);
    irq4 = irq5 = irq14 = LIB_NULL;
    ibmpc_hardware_test_board_base_pic_ocw3_initialize(&fixture, 0x03u);
    ibmpc_hardware_test_board_base_pic_ocw3_raise(&fixture, &irq5, 5u);
    ibmpc_hardware_test_board_base_pic_port_write(fixture.machine, 0x0020u, 0x0cu);
    failed |= ibmpc_hardware_test_board_base_pic_port_read(fixture.machine, 0x0020u) !=
        (IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_POLL_I | 5u) || ibmpc_hardware_test_board_base_pic_read(fixture.master, 0x0bu) != 0u;
    ibmpc_hardware_test_board_base_pic_ocw3_finalize(&fixture);
    irq4 = irq5 = irq14 = LIB_NULL;

    ibmpc_hardware_test_board_base_pic_ocw3_initialize(&fixture, 0x01u);
    ibmpc_hardware_test_board_base_pic_ocw3_raise(&fixture, &irq14, 14u);
    ibmpc_hardware_board_base_pic_refresh(fixture.master, fixture.slave);
    ibmpc_hardware_test_board_base_pic_port_write(fixture.machine, 0x0020u, 0x0cu);
    failed |= ibmpc_hardware_test_board_base_pic_port_read(fixture.machine, 0x0020u) !=
        (IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_POLL_I | 2u) || ibmpc_hardware_test_board_base_pic_read(fixture.master, 0x0au) != 0u ||
        ibmpc_hardware_test_board_base_pic_read(fixture.master, 0x0bu) != IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_ISR_IRQ(2u);
    ibmpc_hardware_test_board_base_pic_port_write(fixture.machine, 0x00a0u, 0x0cu);
    failed |= ibmpc_hardware_test_board_base_pic_port_read(fixture.machine, 0x00a0u) !=
        (IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_POLL_I | 6u) || ibmpc_hardware_test_board_base_pic_read(fixture.slave, 0x0bu) != IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_ISR_IRQ(6u);
    failed |= ibmpc_hardware_test_board_base_pic_read(fixture.master, 0x0au) != 0u;
    ibmpc_hardware_test_board_base_pic_ocw3_finalize(&fixture);
    irq4 = irq5 = irq14 = LIB_NULL;
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_pic_ocw3_test_special_mask(void)
{
    ibmpc_hardware_test_board_base_pic_ocw3_fixture fixture;
    ibmpc_hardware_board_base_pic_irq_source *irq1 = LIB_NULL;
    ibmpc_hardware_board_base_pic_irq_source *irq5 = LIB_NULL;
    lib_i32 failed = 0;

    ibmpc_hardware_test_board_base_pic_ocw3_initialize(&fixture, 0x01u);
    ibmpc_hardware_test_board_base_pic_ocw3_raise(&fixture, &irq1, 1u);
    failed |= ibmpc_hardware_board_base_pic_get_interrupt(fixture.master, fixture.slave) != 0x09u;
    ibmpc_hardware_test_board_base_pic_ocw3_raise(&fixture, &irq5, 5u);
    failed |= ibmpc_hardware_board_base_pic_scan_interrupt(fixture.master, fixture.slave);
    ibmpc_hardware_test_board_base_pic_port_write(fixture.machine, 0x0020u, 0x68u);
    ibmpc_hardware_test_board_base_pic_port_write(fixture.machine, 0x0021u, IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_OCW1_IMR(1u));
    failed |= ibmpc_hardware_test_board_base_pic_read(fixture.master, 0x0bu) != IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_ISR_IRQ(1u) ||
        !ibmpc_hardware_board_base_pic_scan_interrupt(fixture.master, fixture.slave) ||
        ibmpc_hardware_board_base_pic_get_interrupt(fixture.master, fixture.slave) != 0x0du;
    ibmpc_hardware_test_board_base_pic_port_write(fixture.machine, 0x0020u, 0x20u);
    failed |= ibmpc_hardware_test_board_base_pic_read(fixture.master, 0x0bu) != IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_ISR_IRQ(1u);
    ibmpc_hardware_test_board_base_pic_port_write(fixture.machine, 0x0021u, 0u);
    ibmpc_hardware_test_board_base_pic_port_write(fixture.machine, 0x0020u, 0x20u);
    failed |= ibmpc_hardware_test_board_base_pic_read(fixture.master, 0x0bu) != 0u;
    ibmpc_hardware_test_board_base_pic_port_write(fixture.machine, 0x0020u, 0x48u);
    /* Exact OCW3 bit retention is covered by the independent chip corpus. */
    ibmpc_hardware_test_board_base_pic_ocw3_finalize(&fixture);
    irq1 = irq5 = LIB_NULL;
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_pic_ocw3_test_sfnm(void)
{
    ibmpc_hardware_test_board_base_pic_ocw3_fixture fixture;
    ibmpc_hardware_board_base_pic_irq_source *irq8 = LIB_NULL;
    ibmpc_hardware_board_base_pic_irq_source *irq14 = LIB_NULL;
    lib_i32 failed = 0;

    ibmpc_hardware_test_board_base_pic_ocw3_initialize(&fixture, 0x01u);
    ibmpc_hardware_test_board_base_pic_ocw3_raise(&fixture, &irq14, 14u);
    ibmpc_hardware_board_base_pic_refresh(fixture.master, fixture.slave);
    failed |= ibmpc_hardware_board_base_pic_get_interrupt(fixture.master, fixture.slave) != 0x76u;
    ibmpc_hardware_test_board_base_pic_ocw3_raise(&fixture, &irq8, 8u);
    ibmpc_hardware_board_base_pic_refresh(fixture.master, fixture.slave);
    failed |= ibmpc_hardware_board_base_pic_scan_interrupt(fixture.master, fixture.slave);
    ibmpc_hardware_test_board_base_pic_ocw3_finalize(&fixture);
    irq8 = irq14 = LIB_NULL;

    ibmpc_hardware_test_board_base_pic_ocw3_initialize(&fixture, 0x11u);
    ibmpc_hardware_test_board_base_pic_ocw3_raise(&fixture, &irq14, 14u);
    ibmpc_hardware_board_base_pic_refresh(fixture.master, fixture.slave);
    failed |= ibmpc_hardware_board_base_pic_get_interrupt(fixture.master, fixture.slave) != 0x76u;
    ibmpc_hardware_test_board_base_pic_ocw3_raise(&fixture, &irq8, 8u);
    ibmpc_hardware_board_base_pic_refresh(fixture.master, fixture.slave);
    failed |= !ibmpc_hardware_board_base_pic_scan_interrupt(fixture.master, fixture.slave) ||
        ibmpc_hardware_board_base_pic_get_interrupt(fixture.master, fixture.slave) != 0x70u;
    ibmpc_hardware_test_board_base_pic_ocw3_finalize(&fixture);
    irq8 = irq14 = LIB_NULL;
    return failed;
}

lib_i32 main(void)
{
    lib_i32 failed = 0;

    failed |= ibmpc_hardware_test_board_base_pic_ocw3_test_read_and_poll();
    failed |= ibmpc_hardware_test_board_base_pic_ocw3_test_special_mask();
    failed |= ibmpc_hardware_test_board_base_pic_ocw3_test_sfnm();
    if (failed != 0) return 1;
    lib_c_printf("PIC-OCW3:OK\n");
    return 0;
}
