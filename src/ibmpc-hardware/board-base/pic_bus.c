/* Copyright 2012-2026 Neko. */
#include "lib/types/memory_interface.h"
#include "ibmpc-hardware/board-base/pic_bus.h"
#include "ibmpc-hardware/board-base/io_apic.h"

lib_status ibmpc_hardware_board_base_io_apic_install(ibmpc_hardware_board_base_pic_bus *master, x86_core_base_machine_context *machine)
{
    /* The bus owns cleanup even if route registration fails. */
    return ibmpc_hardware_board_base_io_apic_create(&master->io, machine);
}

void ibmpc_hardware_board_base_pic_refresh(ibmpc_hardware_board_base_pic_bus *master,
    ibmpc_hardware_board_base_pic_bus *slave)
{
    ibmpc_hardware_chips_pic8259_request request;
    lib_u8 address;
    lib_u8 cascade = 0u;
    if (master == LIB_NULL || slave == LIB_NULL) return;
    ibmpc_hardware_chips_pic8259_set_inputs(slave->device, slave->levels, 0u, 0u);
    if (ibmpc_hardware_chips_pic8259_cascade_address(slave->device, &address) &&
        ibmpc_hardware_chips_pic8259_select(slave->device, &request) == LIB_STATUS_OK) {
        cascade = (lib_u8)(1u << address);
    }
    ibmpc_hardware_chips_pic8259_set_inputs(master->device, master->levels, 0u, cascade);
    slave->refresh_due = LIB_FALSE;
}

void ibmpc_hardware_board_base_pic_refresh_pending(ibmpc_hardware_board_base_pic_bus *master,
    ibmpc_hardware_board_base_pic_bus *slave)
{
    if (slave != LIB_NULL && slave->refresh_due)
        ibmpc_hardware_board_base_pic_refresh(master, slave);
}

lib_status ibmpc_hardware_board_base_pic_read_register(ibmpc_hardware_board_base_pic_bus *bus,
    lib_u8 selector, lib_u8 *out_value)
{
    if (bus == LIB_NULL || out_value == LIB_NULL || selector > 1u)
        return LIB_STATUS_INVALID_ARGUMENT;
    ibmpc_hardware_chips_pic8259_read_register(bus->device, selector, out_value);
    if (bus == bus->slave) ibmpc_hardware_board_base_pic_refresh(bus->master, bus->slave);
    else if (selector == 0u)
        bus->slave->refresh_due = LIB_TRUE; /* A master poll can consume cascade. */
    return LIB_STATUS_OK;
}

lib_status ibmpc_hardware_board_base_pic_write_register(ibmpc_hardware_board_base_pic_bus *bus,
    lib_u8 selector, lib_u8 value)
{
    if (bus == LIB_NULL || selector > 1u) return LIB_STATUS_INVALID_ARGUMENT;
    ibmpc_hardware_chips_pic8259_write_register(bus->device, selector, value);
    ibmpc_hardware_board_base_pic_refresh(bus->master, bus->slave);
    return LIB_STATUS_OK;
}

lib_status ibmpc_hardware_board_base_pic_capture_registers(const ibmpc_hardware_board_base_pic_bus *bus,
    ibmpc_hardware_chips_pic8259_register_state *out_state)
{
    if (bus == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    return ibmpc_hardware_chips_pic8259_capture_registers(bus->device, out_state);
}

static lib_status ibmpc_hardware_board_base_pic_bus_read(void *owner, lib_u16 port_id, lib_u64 tick,
    lib_u32 *out_value)
{
    (void)tick;
    ibmpc_hardware_board_base_pic_bus *bus = owner;
    lib_u8 value = 0u;

    if (bus == LIB_NULL || out_value == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    ibmpc_hardware_board_base_pic_read_register(bus, (lib_u8)(port_id & 1u), &value);
    *out_value = value;
    return LIB_STATUS_OK;
}

static lib_status ibmpc_hardware_board_base_pic_bus_write(void *owner, lib_u16 port_id,
    lib_u8 access_bytes, lib_u32 value)
{
    ibmpc_hardware_board_base_pic_bus *bus = owner;

    (void)access_bytes;
    if (bus == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    return ibmpc_hardware_board_base_pic_write_register(bus, (lib_u8)(port_id & 1u),
        (lib_u8)value);
}

lib_status ibmpc_hardware_board_base_pic_initialize(ibmpc_hardware_board_base_pic_bus **out_master,
    ibmpc_hardware_board_base_pic_bus **out_slave, x86_core_base_machine_context *machine,
    ibmpc_hardware_board_base_pic_topology topology)
{
    x86_core_base_machine_port_route routes[4];
    lib_status status;
    lib_u8 index;
    lib_u8 count;
    ibmpc_hardware_board_base_pic_bus *master;
    ibmpc_hardware_board_base_pic_bus *slave;
    if (out_master == LIB_NULL || out_slave == LIB_NULL || out_master == out_slave ||
        machine == LIB_NULL || (topology != IBMPC_HARDWARE_BOARD_BASE_PIC_TOPOLOGY_CASCADED &&
        topology != IBMPC_HARDWARE_BOARD_BASE_PIC_TOPOLOGY_SINGLE)) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    *out_master = *out_slave = LIB_NULL;
    master = lib_allocate_zero(2u, sizeof(*master));
    if (master == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    slave = master + 1;
    master->master = slave->master = master;
    master->slave = slave->slave = slave;
    status = ibmpc_hardware_chips_pic8259_create(LIB_TRUE, &master->device);
    if (status == LIB_STATUS_OK) status = ibmpc_hardware_chips_pic8259_create(LIB_FALSE, &slave->device);
    if (status != LIB_STATUS_OK) {
        ibmpc_hardware_board_base_pic_finalize(master, slave);
        return status;
    }
    count = topology == IBMPC_HARDWARE_BOARD_BASE_PIC_TOPOLOGY_CASCADED ? 4u : 2u;
    for (index = 0u; index < count; ++index) {
        ibmpc_hardware_board_base_pic_bus *bus = index < 2u ? master : slave;
        lib_u16 address = (lib_u16)((index < 2u ? 0x20u : 0xa0u) + (index & 1u));
        routes[index] = (x86_core_base_machine_port_route) {address, ibmpc_hardware_board_base_pic_bus_read,
            ibmpc_hardware_board_base_pic_bus_write, bus, LIB_FALSE, 0u};
    }
    status = x86_core_base_machine_install_port_routes(machine, routes, count);
    if (status != LIB_STATUS_OK) {
        ibmpc_hardware_board_base_pic_finalize(master, slave);
        return status;
    }
    *out_master = master;
    *out_slave = slave;
    return LIB_STATUS_OK;
}

void ibmpc_hardware_board_base_pic_reset(ibmpc_hardware_board_base_pic_bus *master, ibmpc_hardware_board_base_pic_bus *slave)
{
    if (master == LIB_NULL || slave == LIB_NULL) return;
    if (master->io) ibmpc_hardware_board_base_io_apic_reset(master->io);
    ibmpc_hardware_chips_pic8259_reset(master->device);
    ibmpc_hardware_chips_pic8259_reset(slave->device);
    ibmpc_hardware_board_base_pic_refresh(master, slave);
}

void ibmpc_hardware_board_base_pic_finalize(ibmpc_hardware_board_base_pic_bus *master, ibmpc_hardware_board_base_pic_bus *slave)
{
    ibmpc_hardware_board_base_pic_irq_source *source;
    if (master != LIB_NULL) {
        while ((source = master->sources) != LIB_NULL) {
            master->sources = source->next;
            lib_release(source);
        }
        lib_release(master->io);
        ibmpc_hardware_chips_pic8259_destroy(master->device);
        master->device = LIB_NULL;
    }
    if (slave != LIB_NULL) {
        ibmpc_hardware_chips_pic8259_destroy(slave->device);
        slave->device = LIB_NULL;
    }
    lib_release(master);
}

void ibmpc_hardware_board_base_pic_set_irq_timing(ibmpc_hardware_board_base_pic_bus *master,
    ibmpc_hardware_board_base_pic_bus *slave, const ibmpc_hardware_board_base_pic_irq_timing *timing)
{
    if (master == LIB_NULL || slave == LIB_NULL || timing == LIB_NULL) return;
    ibmpc_hardware_chips_pic8259_set_irq_timing(master->device, timing->unmask_delivery_ticks);
    ibmpc_hardware_chips_pic8259_set_irq_timing(slave->device, timing->unmask_delivery_ticks + 8u);
}

void ibmpc_hardware_board_base_pic_advance(ibmpc_hardware_board_base_pic_bus *master,
    ibmpc_hardware_board_base_pic_bus *slave, lib_u64 elapsed_ticks)
{
    if (master == LIB_NULL || slave == LIB_NULL) return;
    ibmpc_hardware_chips_pic8259_advance(master->device, elapsed_ticks);
    if (ibmpc_hardware_chips_pic8259_advance(slave->device, elapsed_ticks))
        slave->refresh_due = LIB_TRUE;
}

lib_status ibmpc_hardware_board_base_pic_ticks_until_event(const ibmpc_hardware_board_base_pic_bus *master,
    const ibmpc_hardware_board_base_pic_bus *slave, lib_u64 *out_ticks)
{
    lib_u64 first;
    lib_u64 second;
    lib_status first_status;
    lib_status second_status;
    if (master == LIB_NULL || slave == LIB_NULL || out_ticks == LIB_NULL) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    first_status = ibmpc_hardware_chips_pic8259_ticks_until_event(master->device, &first);
    second_status = ibmpc_hardware_chips_pic8259_ticks_until_event(slave->device, &second);
    if (first_status != LIB_STATUS_OK && second_status != LIB_STATUS_OK) {
        return LIB_STATUS_INVALID_STATE;
    }
    *out_ticks = first_status != LIB_STATUS_OK ? second :
        (second_status == LIB_STATUS_OK && second < first ? second : first);
    return LIB_STATUS_OK;
}

lib_status ibmpc_hardware_board_base_pic_irq_source_bind(ibmpc_hardware_board_base_pic_irq_source **out_source,
    ibmpc_hardware_board_base_pic_bus *master, ibmpc_hardware_board_base_pic_bus *slave, lib_u8 irq_id)
{
    ibmpc_hardware_board_base_pic_irq_source *source;
    if (out_source == LIB_NULL || master == LIB_NULL || slave == LIB_NULL ||
        master->master != master || master->slave != slave ||
        irq_id >= 16u || irq_id == 2u) return LIB_STATUS_INVALID_ARGUMENT;
    source = *out_source;
    if (source != LIB_NULL &&
        (source->master != master || source->slave != slave))
        return LIB_STATUS_INVALID_STATE;
    if (source == LIB_NULL) {
        source = lib_allocate_zero(1u, sizeof(*source));
        if (source == LIB_NULL) return LIB_STATUS_NO_MEMORY;
        source->next = master->sources;
        master->sources = source;
    }
    source->asserted = LIB_FALSE;
    source->master = master;
    source->slave = slave;
    source->irq = irq_id;
    *out_source = source;
    return LIB_STATUS_OK;
}

lib_bool ibmpc_hardware_board_base_pic_irq_source_is_asserted(const ibmpc_hardware_board_base_pic_irq_source *source)
{
    return source != LIB_NULL && source->asserted;
}

void ibmpc_hardware_board_base_pic_irq_source_assert(ibmpc_hardware_board_base_pic_irq_source *source)
{
    ibmpc_hardware_board_base_pic_bus *bus;
    lib_u8 line;
    lib_u8 edge;
    if (source == LIB_NULL || source->asserted || source->master == LIB_NULL ||
        source->slave == LIB_NULL || source->irq >= 16u) return;
    bus = source->irq < 8u ? source->master : source->slave;
    line = source->irq & 7u;
    edge = (lib_u8)((1u << line) & ~bus->levels);
    source->asserted = LIB_TRUE;
    if (edge != 0u) bus->levels |= edge;
    else if (bus->additional_sources[line] < 254u) ++bus->additional_sources[line];
    if (edge && source->master->io)
        ibmpc_hardware_board_base_io_apic_line(source->master->io, source->irq, LIB_TRUE);
    ibmpc_hardware_chips_pic8259_set_inputs(bus->device, bus->levels, edge, 0u);
    ibmpc_hardware_board_base_pic_refresh(source->master, source->slave);
}

void ibmpc_hardware_board_base_pic_irq_source_deassert(ibmpc_hardware_board_base_pic_irq_source *source)
{
    ibmpc_hardware_board_base_pic_bus *bus;
    lib_u8 line;
    if (source == LIB_NULL || !source->asserted) return;
    source->asserted = LIB_FALSE;
    if (source->master == LIB_NULL || source->slave == LIB_NULL || source->irq >= 16u) return;
    bus = source->irq < 8u ? source->master : source->slave;
    line = source->irq & 7u;
    if (bus->additional_sources[line] != 0u) --bus->additional_sources[line];
    else if ((bus->levels & (1u << line)) != 0u) bus->levels &= (lib_u8)~(1u << line);
    else return;
    if (source->master->io && !(bus->levels & (1u << line)))
        ibmpc_hardware_board_base_io_apic_line(source->master->io, source->irq, LIB_FALSE);
    ibmpc_hardware_board_base_pic_refresh(source->master, source->slave);
}

void ibmpc_hardware_board_base_pic_timer_output(void *owner, lib_u8 asserted)
{
    if (asserted) ibmpc_hardware_board_base_pic_irq_source_assert(owner);
    else ibmpc_hardware_board_base_pic_irq_source_deassert(owner);
}

lib_u8 ibmpc_hardware_board_base_pic_scan_interrupt(ibmpc_hardware_board_base_pic_bus *master,
    ibmpc_hardware_board_base_pic_bus *slave)
{
    ibmpc_hardware_chips_pic8259_request request;
    if (master == LIB_NULL || slave == LIB_NULL) return LIB_FALSE;
    if (master->io && ibmpc_hardware_board_base_io_apic_isolated(master->io)) return LIB_FALSE;
    if (ibmpc_hardware_chips_pic8259_select(master->device, &request) != LIB_STATUS_OK) return LIB_FALSE;
    return !request.cascade ||
        ibmpc_hardware_chips_pic8259_select(slave->device, &request) == LIB_STATUS_OK;
}

lib_u8 ibmpc_hardware_board_base_pic_peek_interrupt(ibmpc_hardware_board_base_pic_bus *master,
    ibmpc_hardware_board_base_pic_bus *slave)
{
    ibmpc_hardware_chips_pic8259_request request;
    if (master == LIB_NULL || slave == LIB_NULL ||
        ibmpc_hardware_chips_pic8259_select(master->device, &request) != LIB_STATUS_OK) return 0u;
    if (request.cascade &&
        ibmpc_hardware_chips_pic8259_select(slave->device, &request) != LIB_STATUS_OK) return 0u;
    return request.vector;
}

lib_u8 ibmpc_hardware_board_base_pic_get_interrupt(ibmpc_hardware_board_base_pic_bus *master,
    ibmpc_hardware_board_base_pic_bus *slave)
{
    ibmpc_hardware_chips_pic8259_request request;
    if (master == LIB_NULL || slave == LIB_NULL) return 0u;
    request = ibmpc_hardware_chips_pic8259_acknowledge(master->device);
    if (request.cascade) {
        request = ibmpc_hardware_chips_pic8259_acknowledge(slave->device);
        ibmpc_hardware_board_base_pic_refresh(master, slave);
    }
    return request.vector;
}
