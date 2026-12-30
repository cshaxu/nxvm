#include "lib/types/test_interface.h"
#include "pic_fixture.h"
#include "lib/types/memory_interface.h"
#include "lib/types/file_interface.h"

#include "ibmpc-hardware/board-base/pic_bus.h"
#include "ibmpc-hardware/board-base/pit_bus_interface.h"
#include "x86-core-base/machine/machine_interface.h"

static lib_bool ibmpc_hardware_test_board_base_pic_lifecycle_fail_allocation;

static void *ibmpc_hardware_test_board_base_pic_lifecycle_allocate_zero(lib_size count, lib_size bytes)
{
    if (ibmpc_hardware_test_board_base_pic_lifecycle_fail_allocation) return LIB_NULL;
    return lib_allocate_zero(count, bytes);
}

/* Same-owner construction failure seam; no production test hook or ABI. */
#define lib_allocate_zero ibmpc_hardware_test_board_base_pic_lifecycle_allocate_zero
#include "ibmpc-hardware/board-base/pic_bus.c"
#undef lib_allocate_zero

typedef struct ibmpc_hardware_test_board_base_pic_lifecycle_fixture {
    ibmpc_hardware_board_base_pic_bus *master;
    ibmpc_hardware_board_base_pic_bus *slave;
    x86_core_base_machine_context *machine;
} ibmpc_hardware_test_board_base_pic_lifecycle_fixture;

static void ibmpc_hardware_test_board_base_pic_lifecycle_initialize(ibmpc_hardware_test_board_base_pic_lifecycle_fixture *fixture,
    lib_u8 icw1, ibmpc_hardware_chips_pit825x_device *pit)
{
    const x86_core_base_machine_executor_config config = {
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386,
        .memory_bytes = (2u * 1024u * 1024u)
    };
    *fixture = (ibmpc_hardware_test_board_base_pic_lifecycle_fixture){0};
    if (x86_core_base_machine_neutral_create(&config, &fixture->machine) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_pic_initialize(&fixture->master, &fixture->slave, fixture->machine,
            IBMPC_HARDWARE_BOARD_BASE_PIC_TOPOLOGY_CASCADED) != LIB_STATUS_OK ||
        (pit != LIB_NULL && ibmpc_hardware_board_base_pit_install_ports(fixture->machine, pit,
            0x0040u) != LIB_STATUS_OK) ||
        x86_core_base_machine_freeze_execution_providers(fixture->machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(fixture->machine) != LIB_STATUS_OK) {
        ibmpc_hardware_board_base_pic_finalize(fixture->master, fixture->slave);
        x86_core_base_machine_destroy(fixture->machine);
        lib_test_assert(LIB_FALSE);
    }
    ibmpc_hardware_board_base_pic_reset(fixture->master, fixture->slave);
    ibmpc_hardware_test_board_base_pic_port_write(fixture->machine, 0x0020u, icw1);
    ibmpc_hardware_test_board_base_pic_port_write(fixture->machine, 0x0021u, 0x08u);
    ibmpc_hardware_test_board_base_pic_port_write(fixture->machine, 0x0021u, 0x04u);
    ibmpc_hardware_test_board_base_pic_port_write(fixture->machine, 0x0021u, 0x01u);
    ibmpc_hardware_test_board_base_pic_port_write(fixture->machine, 0x00a0u, icw1);
    ibmpc_hardware_test_board_base_pic_port_write(fixture->machine, 0x00a1u, 0x70u);
    ibmpc_hardware_test_board_base_pic_port_write(fixture->machine, 0x00a1u, 0x02u);
    ibmpc_hardware_test_board_base_pic_port_write(fixture->machine, 0x00a1u, 0x01u);
}

static void ibmpc_hardware_test_board_base_pic_lifecycle_finalize(ibmpc_hardware_test_board_base_pic_lifecycle_fixture *fixture)
{
    ibmpc_hardware_board_base_pic_finalize(fixture->master, fixture->slave);
    x86_core_base_machine_destroy(fixture->machine);
}

static void ibmpc_hardware_test_board_base_pic_lifecycle_eoi(ibmpc_hardware_test_board_base_pic_lifecycle_fixture *fixture,
    lib_bool slave)
{
    if (slave) ibmpc_hardware_test_board_base_pic_port_write(fixture->machine, 0x00a0u, 0x20u);
    ibmpc_hardware_test_board_base_pic_port_write(fixture->machine, 0x0020u, 0x20u);
}

static void ibmpc_hardware_test_board_base_pic_lifecycle_bind(ibmpc_hardware_test_board_base_pic_lifecycle_fixture *fixture,
    ibmpc_hardware_board_base_pic_irq_source **source, lib_u8 irq)
{
    if (ibmpc_hardware_board_base_pic_irq_source_bind(source, fixture->master, fixture->slave,
            irq) != LIB_STATUS_OK) {
        ibmpc_hardware_test_board_base_pic_lifecycle_finalize(fixture);
        lib_test_assert(LIB_FALSE);
    }
}

static lib_i32 ibmpc_hardware_test_board_base_pic_lifecycle_test_master_level(void)
{
    ibmpc_hardware_test_board_base_pic_lifecycle_fixture fixture;
    ibmpc_hardware_board_base_pic_irq_source *first = LIB_NULL;
    ibmpc_hardware_board_base_pic_irq_source *second = LIB_NULL;
    lib_i32 failed = 0;

    ibmpc_hardware_test_board_base_pic_lifecycle_initialize(&fixture, 0x19u, LIB_NULL);
    ibmpc_hardware_test_board_base_pic_lifecycle_bind(&fixture, &first, 5u);
    ibmpc_hardware_test_board_base_pic_lifecycle_bind(&fixture, &second, 5u);
    ibmpc_hardware_board_base_pic_irq_source_assert(first);
    ibmpc_hardware_board_base_pic_irq_source_assert(second);
    failed |= fixture.master->additional_sources[5u] != 1u ||
        ibmpc_hardware_board_base_pic_get_interrupt(fixture.master, fixture.slave) != 0x0du;
    ibmpc_hardware_test_board_base_pic_lifecycle_eoi(&fixture, LIB_FALSE);
    ibmpc_hardware_board_base_pic_refresh(fixture.master, fixture.slave);
    failed |= !ibmpc_hardware_board_base_pic_scan_interrupt(fixture.master, fixture.slave);
    ibmpc_hardware_board_base_pic_irq_source_deassert(first);
    failed |= (fixture.master->levels & (1u << 5u)) == 0u;
    (void)ibmpc_hardware_board_base_pic_get_interrupt(fixture.master, fixture.slave);
    ibmpc_hardware_test_board_base_pic_lifecycle_eoi(&fixture, LIB_FALSE);
    ibmpc_hardware_board_base_pic_refresh(fixture.master, fixture.slave);
    failed |= !ibmpc_hardware_board_base_pic_scan_interrupt(fixture.master, fixture.slave);
    ibmpc_hardware_board_base_pic_irq_source_deassert(second);
    ibmpc_hardware_board_base_pic_refresh(fixture.master, fixture.slave);
    failed |= ibmpc_hardware_board_base_pic_scan_interrupt(fixture.master, fixture.slave);
    ibmpc_hardware_test_board_base_pic_lifecycle_finalize(&fixture);
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_pic_lifecycle_test_slave_level(void)
{
    ibmpc_hardware_test_board_base_pic_lifecycle_fixture fixture;
    ibmpc_hardware_board_base_pic_irq_source *first = LIB_NULL;
    ibmpc_hardware_board_base_pic_irq_source *second = LIB_NULL;
    lib_i32 failed = 0;

    ibmpc_hardware_test_board_base_pic_lifecycle_initialize(&fixture, 0x19u, LIB_NULL);
    ibmpc_hardware_test_board_base_pic_lifecycle_bind(&fixture, &first, 14u);
    ibmpc_hardware_test_board_base_pic_lifecycle_bind(&fixture, &second, 14u);
    ibmpc_hardware_board_base_pic_irq_source_assert(first);
    ibmpc_hardware_board_base_pic_irq_source_assert(second);
    ibmpc_hardware_board_base_pic_refresh(fixture.master, fixture.slave);
    failed |= fixture.slave->additional_sources[6u] != 1u ||
        ibmpc_hardware_board_base_pic_get_interrupt(fixture.master, fixture.slave) != 0x76u;
    ibmpc_hardware_test_board_base_pic_lifecycle_eoi(&fixture, LIB_TRUE);
    ibmpc_hardware_board_base_pic_refresh(fixture.master, fixture.slave);
    failed |= !ibmpc_hardware_board_base_pic_scan_interrupt(fixture.master, fixture.slave);
    ibmpc_hardware_board_base_pic_irq_source_deassert(first);
    (void)ibmpc_hardware_board_base_pic_get_interrupt(fixture.master, fixture.slave);
    ibmpc_hardware_test_board_base_pic_lifecycle_eoi(&fixture, LIB_TRUE);
    ibmpc_hardware_board_base_pic_refresh(fixture.master, fixture.slave);
    failed |= (fixture.slave->levels & (1u << 6u)) == 0u ||
        !ibmpc_hardware_board_base_pic_scan_interrupt(fixture.master, fixture.slave);
    ibmpc_hardware_board_base_pic_irq_source_deassert(second);
    ibmpc_hardware_board_base_pic_refresh(fixture.master, fixture.slave);
    failed |= ibmpc_hardware_board_base_pic_scan_interrupt(fixture.master, fixture.slave);
    ibmpc_hardware_test_board_base_pic_lifecycle_finalize(&fixture);
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_pic_lifecycle_test_pit_reset(void)
{
    ibmpc_hardware_test_board_base_pic_lifecycle_fixture fixture;
    ibmpc_hardware_chips_pit825x_device *pit = LIB_NULL;
    ibmpc_hardware_board_base_pic_irq_source *irq0 = LIB_NULL;
    lib_i32 failed = 0;

    if (ibmpc_hardware_chips_pit825x_create(IBMPC_HARDWARE_CHIPS_PIT825X_PERSONALITY_8254, &pit) != LIB_STATUS_OK) return 1;
    ibmpc_hardware_test_board_base_pic_lifecycle_initialize(&fixture, 0x11u, pit);
    ibmpc_hardware_test_board_base_pic_lifecycle_bind(&fixture, &irq0, 0u);
    ibmpc_hardware_chips_pit825x_reset(pit);
    ibmpc_hardware_chips_pit825x_set_output(pit, 0u, ibmpc_hardware_board_base_pic_timer_output, irq0);
    ibmpc_hardware_test_board_base_pic_port_write(fixture.machine, 0x0043u, 0x34u);
    ibmpc_hardware_test_board_base_pic_port_write(fixture.machine, 0x0040u, 3u);
    ibmpc_hardware_test_board_base_pic_port_write(fixture.machine, 0x0040u, 0u);
    /* The first clock transfers CR to CE; the IRQ0 edge is the fifth clock. */
    ibmpc_hardware_chips_pit825x_advance(pit, 5u);
    failed |= !irq0->asserted || (fixture.master->levels & (1u << 0u)) == 0u;
    ibmpc_hardware_board_base_pic_reset(fixture.master, fixture.slave);
    ibmpc_hardware_chips_pit825x_reset(pit);
    failed |= irq0->asserted || (fixture.master->levels & (1u << 0u)) != 0u;
    ibmpc_hardware_test_board_base_pic_port_write(fixture.machine, 0x0043u, 0x34u);
    ibmpc_hardware_test_board_base_pic_port_write(fixture.machine, 0x0040u, 3u);
    ibmpc_hardware_test_board_base_pic_port_write(fixture.machine, 0x0040u, 0u);
    ibmpc_hardware_chips_pit825x_advance(pit, 5u);
    failed |= !irq0->asserted || (fixture.master->levels & (1u << 0u)) == 0u ||
        (ibmpc_hardware_test_board_base_pic_read(fixture.master, 0x0au) & IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_IRR_IRQ(0u)) == 0u;
    ibmpc_hardware_chips_pit825x_destroy(pit);
    failed |= irq0->asserted || (fixture.master->levels & (1u << 0u)) != 0u;
    ibmpc_hardware_test_board_base_pic_lifecycle_finalize(&fixture);
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_pic_lifecycle_test_edge_empty_and_bind(void)
{
    ibmpc_hardware_test_board_base_pic_lifecycle_fixture fixture;
    ibmpc_hardware_board_base_pic_irq_source *source = LIB_NULL;
    lib_i32 failed = 0;

    ibmpc_hardware_test_board_base_pic_lifecycle_initialize(&fixture, 0x11u, LIB_NULL);
    lib_memory_set(&source, 0u, sizeof(source));
    failed |= ibmpc_hardware_board_base_pic_irq_source_bind(&source, fixture.master,
        fixture.slave, 2u) != LIB_STATUS_INVALID_ARGUMENT;
    failed |= source != LIB_NULL || ibmpc_hardware_board_base_pic_irq_source_is_asserted(source);
    failed |= ibmpc_hardware_board_base_pic_irq_source_bind(&source, fixture.master,
        fixture.slave, 16u) != LIB_STATUS_INVALID_ARGUMENT;
    failed |= source != LIB_NULL || ibmpc_hardware_board_base_pic_irq_source_is_asserted(source);
    failed |= ibmpc_hardware_board_base_pic_get_interrupt(fixture.master, fixture.slave) != 0x0fu ||
        ibmpc_hardware_test_board_base_pic_read(fixture.master, 0x0bu) != 0u || ibmpc_hardware_test_board_base_pic_read(fixture.slave, 0x0bu) != 0u;
    ibmpc_hardware_test_board_base_pic_lifecycle_bind(&fixture, &source, 1u);
    ibmpc_hardware_board_base_pic_irq_source_assert(source);
    failed |= ibmpc_hardware_board_base_pic_get_interrupt(fixture.master, fixture.slave) != 0x09u;
    ibmpc_hardware_board_base_pic_irq_source_deassert(source);
    ibmpc_hardware_test_board_base_pic_lifecycle_eoi(&fixture, LIB_FALSE);
    failed |= ibmpc_hardware_board_base_pic_scan_interrupt(fixture.master, fixture.slave);
    ibmpc_hardware_test_board_base_pic_lifecycle_finalize(&fixture);
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_pic_lifecycle_test_allocation_rollback(void)
{
    const x86_core_base_machine_executor_config config = {
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386,
        .memory_bytes = (2u * 1024u * 1024u)
    };
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_board_base_pic_bus *master = LIB_NULL;
    ibmpc_hardware_board_base_pic_bus *slave = LIB_NULL;
    ibmpc_hardware_board_base_pic_irq_source *source = LIB_NULL;
    ibmpc_hardware_board_base_pic_irq_source *original;
    lib_i32 failed = 0;

    if (x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK) return 1;
    ibmpc_hardware_test_board_base_pic_lifecycle_fail_allocation = LIB_TRUE;
    failed |= ibmpc_hardware_board_base_pic_initialize(&master, &slave, machine,
        IBMPC_HARDWARE_BOARD_BASE_PIC_TOPOLOGY_CASCADED) != LIB_STATUS_NO_MEMORY;
    failed |= master != LIB_NULL || slave != LIB_NULL;
    ibmpc_hardware_test_board_base_pic_lifecycle_fail_allocation = LIB_FALSE;
    if (failed || ibmpc_hardware_board_base_pic_initialize(&master, &slave, machine,
        IBMPC_HARDWARE_BOARD_BASE_PIC_TOPOLOGY_CASCADED) != LIB_STATUS_OK) {
        x86_core_base_machine_destroy(machine);
        return 1;
    }
    ibmpc_hardware_test_board_base_pic_lifecycle_fail_allocation = LIB_TRUE;
    failed |= ibmpc_hardware_board_base_pic_irq_source_bind(&source, master, slave, 1u) !=
        LIB_STATUS_NO_MEMORY;
    failed |= source != LIB_NULL || master->sources != LIB_NULL;
    ibmpc_hardware_test_board_base_pic_lifecycle_fail_allocation = LIB_FALSE;
    failed |= ibmpc_hardware_board_base_pic_irq_source_bind(&source, master, slave, 1u) !=
        LIB_STATUS_OK;
    original = source;
    ibmpc_hardware_test_board_base_pic_lifecycle_fail_allocation = LIB_TRUE;
    failed |= ibmpc_hardware_board_base_pic_irq_source_bind(&source, master, slave, 1u) !=
        LIB_STATUS_OK || source != original;
    ibmpc_hardware_test_board_base_pic_lifecycle_fail_allocation = LIB_FALSE;
    failed |= ibmpc_hardware_board_base_pic_irq_source_bind(&source, master, slave, 2u) !=
        LIB_STATUS_INVALID_ARGUMENT || source != original;
    ibmpc_hardware_board_base_pic_finalize(master, slave);
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_status ibmpc_hardware_test_board_base_pic_lifecycle_existing_port(void *owner, lib_u16 port,
    lib_u64 tick, lib_u32 *out_value)
{
    (void)port;
    (void)tick;
    *out_value = *(lib_u8 *)owner;
    return LIB_STATUS_OK;
}

static lib_i32 ibmpc_hardware_test_board_base_pic_lifecycle_test_route_rollback(void)
{
    const x86_core_base_machine_executor_config config = {
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386,
        .memory_bytes = (2u * 1024u * 1024u)
    };
    const ibmpc_hardware_board_base_pic_topology topologies[] = {
        IBMPC_HARDWARE_BOARD_BASE_PIC_TOPOLOGY_SINGLE, IBMPC_HARDWARE_BOARD_BASE_PIC_TOPOLOGY_CASCADED
    };
    lib_i32 failed = 0;
    for (lib_size index = 0u; index < sizeof(topologies) / sizeof(topologies[0]); ++index) {
        x86_core_base_machine_context *machine = LIB_NULL;
        ibmpc_hardware_board_base_pic_bus *master = LIB_NULL;
        ibmpc_hardware_board_base_pic_bus *slave = LIB_NULL;
        lib_u8 existing_value = 0x5au;
        lib_u32 value = 0u;
        const lib_u16 collision = topologies[index] == IBMPC_HARDWARE_BOARD_BASE_PIC_TOPOLOGY_SINGLE ?
            0x21u : 0xa1u;
        const x86_core_base_machine_port_route existing = {
            .address = collision, .read = ibmpc_hardware_test_board_base_pic_lifecycle_existing_port,
            .owner = &existing_value
        };
        if (x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK) return 1;
        failed |= x86_core_base_machine_install_port_routes(machine, &existing, 1u) != LIB_STATUS_OK;
        failed |= ibmpc_hardware_board_base_pic_initialize(&master, &slave, machine,
            topologies[index]) != LIB_STATUS_INVALID_STATE;
        failed |= master != LIB_NULL || slave != LIB_NULL;
        failed |= x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
            x86_core_base_machine_reset(machine) != LIB_STATUS_OK;
        failed |= x86_core_base_machine_bus_read(machine, collision, &value) != LIB_STATUS_OK ||
            value != existing_value;
        failed |= x86_core_base_machine_bus_read(machine, 0x20u, &value) != LIB_STATUS_UNSUPPORTED;
        failed |= x86_core_base_machine_bus_read(machine, 0xa0u, &value) != LIB_STATUS_UNSUPPORTED;
        if (collision != 0x21u)
            failed |= x86_core_base_machine_bus_read(machine, 0x21u, &value) != LIB_STATUS_UNSUPPORTED;
        x86_core_base_machine_destroy(machine);
    }
    return failed;
}

lib_i32 main(void)
{
    lib_i32 failed = 0;

    failed |= ibmpc_hardware_test_board_base_pic_lifecycle_test_master_level();
    failed |= ibmpc_hardware_test_board_base_pic_lifecycle_test_slave_level();
    failed |= ibmpc_hardware_test_board_base_pic_lifecycle_test_pit_reset();
    failed |= ibmpc_hardware_test_board_base_pic_lifecycle_test_edge_empty_and_bind();
    failed |= ibmpc_hardware_test_board_base_pic_lifecycle_test_allocation_rollback();
    failed |= ibmpc_hardware_test_board_base_pic_lifecycle_test_route_rollback();
    if (failed != 0) return 1;
    lib_c_printf("PIC-LIFECYCLE:OK\n");
    return 0;
}
