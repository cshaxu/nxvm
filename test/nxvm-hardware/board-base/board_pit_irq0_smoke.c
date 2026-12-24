#include "pic_fixture.h"
#include "lib/types/scalar_interface.h"
#include "lib/types/file_interface.h"

#include "nxvm-hardware/board-base/pic_bus.h"
#include "nxvm-hardware/board-base/pit_bus_interface.h"
#include "x86-core-base/machine/machine_interface.h"

typedef struct nxvm_hardware_test_board_base_pit_irq0_fixture {
    nxvm_hardware_board_base_pic_bus *master;
    nxvm_hardware_board_base_pic_bus *slave;
    nxvm_hardware_chips_pit825x_device *pit;
    x86_core_base_machine_context *machine;
    nxvm_hardware_board_base_pic_irq_source *irq0;
} nxvm_hardware_test_board_base_pit_irq0_fixture;

static void nxvm_hardware_test_board_base_pit_irq0_finalize(nxvm_hardware_test_board_base_pit_irq0_fixture *fixture);

static lib_status nxvm_hardware_test_board_base_pit_irq0_initialize(nxvm_hardware_test_board_base_pit_irq0_fixture *fixture)
{
    const x86_core_base_machine_executor_config config = { .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386, .memory_bytes = (2u * 1024u * 1024u) };
    *fixture = (nxvm_hardware_test_board_base_pit_irq0_fixture){0};
    lib_status status = x86_core_base_machine_neutral_create(&config, &fixture->machine);
    if (status != LIB_STATUS_OK) return status;
    status = nxvm_hardware_board_base_pic_initialize(&fixture->master, &fixture->slave, fixture->machine,
        NXVM_HARDWARE_BOARD_BASE_PIC_TOPOLOGY_CASCADED);
    if (status != LIB_STATUS_OK) goto failed;
    nxvm_hardware_board_base_pic_reset(fixture->master, fixture->slave);
    if ((status = nxvm_hardware_board_base_pic_write_register(fixture->master, 0u, 0x11u)) != LIB_STATUS_OK ||
        (status = nxvm_hardware_board_base_pic_write_register(fixture->master, 1u, 0x08u)) != LIB_STATUS_OK ||
        (status = nxvm_hardware_board_base_pic_write_register(fixture->master, 1u, 0x04u)) != LIB_STATUS_OK ||
        (status = nxvm_hardware_board_base_pic_write_register(fixture->master, 1u, 0x01u)) != LIB_STATUS_OK ||
        (status = nxvm_hardware_board_base_pic_write_register(fixture->slave, 0u, 0x11u)) != LIB_STATUS_OK ||
        (status = nxvm_hardware_board_base_pic_write_register(fixture->slave, 1u, 0x70u)) != LIB_STATUS_OK ||
        (status = nxvm_hardware_board_base_pic_write_register(fixture->slave, 1u, 0x02u)) != LIB_STATUS_OK ||
        (status = nxvm_hardware_board_base_pic_write_register(fixture->slave, 1u, 0x01u)) != LIB_STATUS_OK)
        goto failed;
    status = nxvm_hardware_board_base_pic_irq_source_bind(&fixture->irq0, fixture->master,
        fixture->slave, 0u);
    if (status != LIB_STATUS_OK) goto failed;
    status = nxvm_hardware_chips_pit825x_create(NXVM_HARDWARE_CHIPS_PIT825X_PERSONALITY_8254, &fixture->pit);
    if (status == LIB_STATUS_OK) {
        status = nxvm_hardware_board_base_pit_install_ports(fixture->machine,
            fixture->pit, 0x0040u);
    }
    if (status != LIB_STATUS_OK) goto failed;
    status = x86_core_base_machine_freeze_execution_providers(fixture->machine);
    if (status != LIB_STATUS_OK) goto failed;
    status = x86_core_base_machine_reset(fixture->machine);
    if (status != LIB_STATUS_OK) goto failed;
    nxvm_hardware_chips_pit825x_reset(fixture->pit);
    nxvm_hardware_chips_pit825x_set_output(fixture->pit, 0u,
        nxvm_hardware_board_base_pic_timer_output, fixture->irq0);
    return LIB_STATUS_OK;
failed:
    nxvm_hardware_test_board_base_pit_irq0_finalize(fixture);
    return status;
}

static void nxvm_hardware_test_board_base_pit_irq0_finalize(nxvm_hardware_test_board_base_pit_irq0_fixture *fixture)
{
    nxvm_hardware_chips_pit825x_destroy(fixture->pit);
    nxvm_hardware_board_base_pic_finalize(fixture->master, fixture->slave);
    x86_core_base_machine_destroy(fixture->machine);
}

static void nxvm_hardware_test_board_base_pit_irq0_program(x86_core_base_machine_context *port, lib_u8 control,
    lib_u16 count)
{
    lib_u16 data_port = (lib_u16)(0x0040u +
        ((control >> 6u) & 0x03u));

    nxvm_hardware_test_board_base_pic_port_write(port, 0x0043u, control);
    nxvm_hardware_test_board_base_pic_port_write(port, data_port, count & 0xffu);
    nxvm_hardware_test_board_base_pic_port_write(port, data_port, count >> 8u);
}

static lib_i32 nxvm_hardware_test_board_base_pit_irq0_test_mode2_edge(void)
{
    nxvm_hardware_test_board_base_pit_irq0_fixture fixture;
    lib_i32 failed = 0;

    if (nxvm_hardware_test_board_base_pit_irq0_initialize(&fixture) != LIB_STATUS_OK) return 1;
    nxvm_hardware_test_board_base_pit_irq0_program(fixture.machine, 0x34u, 3u);
    failed |= !nxvm_hardware_board_base_pic_irq_source_is_asserted(fixture.irq0) ||
        !nxvm_hardware_chips_pit825x_get_output(fixture.pit, 0u) ||
        nxvm_hardware_board_base_pic_get_interrupt(fixture.master, fixture.slave) != 0x08u;
    nxvm_hardware_test_board_base_pic_port_write(fixture.machine, 0x0020u, 0x20u);
    nxvm_hardware_chips_pit825x_advance(fixture.pit, 3u);
    failed |= nxvm_hardware_chips_pit825x_get_output(fixture.pit, 0u) ||
        nxvm_hardware_board_base_pic_irq_source_is_asserted(fixture.irq0) || nxvm_hardware_board_base_pic_scan_interrupt(fixture.master,
            fixture.slave);
    nxvm_hardware_chips_pit825x_advance(fixture.pit, 1u);
    failed |= !nxvm_hardware_chips_pit825x_get_output(fixture.pit, 0u) ||
        !nxvm_hardware_board_base_pic_irq_source_is_asserted(fixture.irq0) || (fixture.master->levels & (1u << 0u)) == 0u ||
        nxvm_hardware_board_base_pic_get_interrupt(fixture.master, fixture.slave) != 0x08u;
    nxvm_hardware_test_board_base_pic_port_write(fixture.machine, 0x0020u, 0x20u);
    failed |= nxvm_hardware_test_board_base_pic_read(fixture.master, 0x0bu) != 0u ||
        nxvm_hardware_board_base_pic_scan_interrupt(fixture.master, fixture.slave);
    nxvm_hardware_chips_pit825x_advance(fixture.pit, 2u);
    failed |= nxvm_hardware_chips_pit825x_get_output(fixture.pit, 0u) || nxvm_hardware_board_base_pic_irq_source_is_asserted(fixture.irq0) ||
        (fixture.master->levels & (1u << 0u)) != 0u;
    nxvm_hardware_chips_pit825x_set_gate(fixture.pit, 0u, LIB_FALSE);
    failed |= !nxvm_hardware_chips_pit825x_get_output(fixture.pit, 0u) ||
        !nxvm_hardware_board_base_pic_irq_source_is_asserted(fixture.irq0) ||
        nxvm_hardware_board_base_pic_get_interrupt(fixture.master, fixture.slave) != 0x08u;
    nxvm_hardware_test_board_base_pit_irq0_finalize(&fixture);
    return failed;
}

static lib_i32 nxvm_hardware_test_board_base_pit_irq0_test_counter_forms(void)
{
    nxvm_hardware_test_board_base_pit_irq0_fixture fixture;
    lib_u8 status;
    lib_i32 failed = 0;

    if (nxvm_hardware_test_board_base_pit_irq0_initialize(&fixture) != LIB_STATUS_OK) return 1;
    nxvm_hardware_test_board_base_pic_port_write(fixture.machine, 0x0043u, 0x70u);
    nxvm_hardware_test_board_base_pic_port_write(fixture.machine, 0x0041u, 0x34u);
    nxvm_hardware_test_board_base_pic_port_write(fixture.machine, 0x0043u, 0xe4u);
    failed |= nxvm_hardware_test_board_base_pic_port_read(fixture.machine, 0x0041u) != 0x70u;
    nxvm_hardware_test_board_base_pic_port_write(fixture.machine, 0x0041u, 0x12u);
    nxvm_hardware_test_board_base_pic_port_write(fixture.machine, 0x0043u, 0xe4u);
    failed |= nxvm_hardware_test_board_base_pic_port_read(fixture.machine, 0x0041u) != 0x70u;
    nxvm_hardware_chips_pit825x_advance(fixture.pit, 1u);
    nxvm_hardware_test_board_base_pic_port_write(fixture.machine, 0x0043u, 0xe4u);
    failed |= nxvm_hardware_test_board_base_pic_port_read(fixture.machine, 0x0041u) != 0x30u;
    nxvm_hardware_test_board_base_pic_port_write(fixture.machine, 0x0043u, 0x00d6u);
    failed |= nxvm_hardware_test_board_base_pic_port_read(fixture.machine, 0x0041u) != 0x34u ||
        nxvm_hardware_test_board_base_pic_port_read(fixture.machine, 0x0041u) != 0x12u;
    nxvm_hardware_test_board_base_pit_irq0_program(fixture.machine, 0x75u, 0x0003u);
    nxvm_hardware_chips_pit825x_advance(fixture.pit, 3u);
    failed |= nxvm_hardware_chips_pit825x_get_output(fixture.pit, 1u);
    nxvm_hardware_chips_pit825x_advance(fixture.pit, 1u);
    failed |= !nxvm_hardware_chips_pit825x_get_output(fixture.pit, 1u) ||
        nxvm_hardware_test_board_base_pic_port_read(fixture.machine, 0x0041u) != 0x03u;
    failed |= nxvm_hardware_test_board_base_pic_port_read(fixture.machine, 0x0041u) != 0x00u;
    nxvm_hardware_test_board_base_pic_port_write(fixture.machine, 0x0043u, 0x00e4u);
    status = (lib_u8)nxvm_hardware_test_board_base_pic_port_read(fixture.machine, 0x0041u);
    failed |= status != 0xb5u;
    nxvm_hardware_test_board_base_pit_irq0_finalize(&fixture);
    return failed;
}

static lib_i32 nxvm_hardware_test_board_base_pit_irq0_test_gate_and_reset(void)
{
    nxvm_hardware_test_board_base_pit_irq0_fixture fixture;
    lib_i32 failed = 0;

    if (nxvm_hardware_test_board_base_pit_irq0_initialize(&fixture) != LIB_STATUS_OK) return 1;
    nxvm_hardware_test_board_base_pit_irq0_program(fixture.machine, 0x32u, 3u);
    nxvm_hardware_chips_pit825x_set_gate(fixture.pit, 0u, LIB_FALSE);
    nxvm_hardware_chips_pit825x_advance(fixture.pit, 4u);
    failed |= !nxvm_hardware_chips_pit825x_get_output(fixture.pit, 0u) ||
        !nxvm_hardware_board_base_pic_irq_source_is_asserted(fixture.irq0) ||
        nxvm_hardware_board_base_pic_get_interrupt(fixture.master, fixture.slave) != 0x08u;
    nxvm_hardware_test_board_base_pic_port_write(fixture.machine, 0x0020u, 0x20u);
    nxvm_hardware_chips_pit825x_set_gate(fixture.pit, 0u, LIB_TRUE);
    nxvm_hardware_chips_pit825x_advance(fixture.pit, 4u);
    failed |= !nxvm_hardware_chips_pit825x_get_output(fixture.pit, 0u) || !nxvm_hardware_board_base_pic_irq_source_is_asserted(fixture.irq0);
    nxvm_hardware_board_base_pic_reset(fixture.master, fixture.slave);
    nxvm_hardware_chips_pit825x_reset(fixture.pit);
    failed |= nxvm_hardware_board_base_pic_irq_source_is_asserted(fixture.irq0) || (fixture.master->levels & (1u << 0u)) != 0u ||
        nxvm_hardware_chips_pit825x_get_output(fixture.pit, 0u);
    nxvm_hardware_test_board_base_pit_irq0_finalize(&fixture);
    return failed;
}

lib_i32 main(void)
{
    lib_i32 failed = 0;

    failed |= nxvm_hardware_test_board_base_pit_irq0_test_mode2_edge();
    failed |= nxvm_hardware_test_board_base_pit_irq0_test_counter_forms();
    failed |= nxvm_hardware_test_board_base_pit_irq0_test_gate_and_reset();
    if (failed != 0) return 1;
    lib_c_printf("PIT-IRQ0:OK\n");
    return 0;
}
