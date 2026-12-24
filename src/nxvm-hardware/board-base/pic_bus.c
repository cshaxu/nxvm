/* Copyright 2012-2026 Neko. */
#include "lib/types/memory_interface.h"
#include "nxvm-hardware/board-base/pic_bus.h"
#include "nxvm-hardware/board-base/io_apic.h"

lib_status nxvm_hardware_board_base_io_apic_install(nxvm_hardware_board_base_pic_bus *master, x86_core_base_machine_context *machine)
{
    /* The bus owns cleanup even if route registration fails. */
    return nxvm_hardware_board_base_io_apic_create(&master->io, machine);
}

void nxvm_hardware_board_base_pic_refresh(nxvm_hardware_board_base_pic_bus *master,
    nxvm_hardware_board_base_pic_bus *slave)
{
    nxvm_hardware_chips_pic8259_request request;
    lib_u8 address;
    lib_u8 cascade = 0u;
    if (master == LIB_NULL || slave == LIB_NULL) return;
    nxvm_hardware_chips_pic8259_set_inputs(slave->device, slave->levels, 0u, 0u);
    if (nxvm_hardware_chips_pic8259_cascade_address(slave->device, &address) &&
        nxvm_hardware_chips_pic8259_select(slave->device, &request) == LIB_STATUS_OK) {
        cascade = (lib_u8)(1u << address);
    }
    nxvm_hardware_chips_pic8259_set_inputs(master->device, master->levels, 0u, cascade);
    slave->refresh_due = LIB_FALSE;
}

void nxvm_hardware_board_base_pic_refresh_pending(nxvm_hardware_board_base_pic_bus *master,
    nxvm_hardware_board_base_pic_bus *slave)
{
    if (slave != LIB_NULL && slave->refresh_due)
        nxvm_hardware_board_base_pic_refresh(master, slave);
}

lib_status nxvm_hardware_board_base_pic_read_register(nxvm_hardware_board_base_pic_bus *bus,
    lib_u8 selector, lib_u8 *out_value)
{
    if (bus == LIB_NULL || out_value == LIB_NULL || selector > 1u)
        return LIB_STATUS_INVALID_ARGUMENT;
    nxvm_hardware_chips_pic8259_read_register(bus->device, selector, out_value);
    if (bus == bus->slave) nxvm_hardware_board_base_pic_refresh(bus->master, bus->slave);
    else if (selector == 0u)
        bus->slave->refresh_due = LIB_TRUE; /* A master poll can consume cascade. */
    return LIB_STATUS_OK;
}

lib_status nxvm_hardware_board_base_pic_write_register(nxvm_hardware_board_base_pic_bus *bus,
    lib_u8 selector, lib_u8 value)
{
    if (bus == LIB_NULL || selector > 1u) return LIB_STATUS_INVALID_ARGUMENT;
    nxvm_hardware_chips_pic8259_write_register(bus->device, selector, value);
    nxvm_hardware_board_base_pic_refresh(bus->master, bus->slave);
    return LIB_STATUS_OK;
}

lib_status nxvm_hardware_board_base_pic_capture_registers(const nxvm_hardware_board_base_pic_bus *bus,
    nxvm_hardware_chips_pic8259_register_state *out_state)
{
    if (bus == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    return nxvm_hardware_chips_pic8259_capture_registers(bus->device, out_state);
}

static lib_status nxvm_hardware_board_base_pic_bus_read(void *owner, lib_u16 port_id, lib_u64 tick,
    lib_u32 *out_value)
{
    (void)tick;
    nxvm_hardware_board_base_pic_bus *bus = owner;
    lib_u8 value = 0u;

    if (bus == LIB_NULL || out_value == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    nxvm_hardware_board_base_pic_read_register(bus, (lib_u8)(port_id & 1u), &value);
    *out_value = value;
    return LIB_STATUS_OK;
}

static lib_status nxvm_hardware_board_base_pic_bus_write(void *owner, lib_u16 port_id,
    lib_u8 access_bytes, lib_u32 value)
{
    nxvm_hardware_board_base_pic_bus *bus = owner;

    (void)access_bytes;
    if (bus == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    return nxvm_hardware_board_base_pic_write_register(bus, (lib_u8)(port_id & 1u),
        (lib_u8)value);
}

lib_status nxvm_hardware_board_base_pic_initialize(nxvm_hardware_board_base_pic_bus **out_master,
    nxvm_hardware_board_base_pic_bus **out_slave, x86_core_base_machine_context *machine,
    nxvm_hardware_board_base_pic_topology topology)
{
    x86_core_base_machine_port_route routes[4];
    lib_status status;
    lib_u8 index;
    lib_u8 count;
    nxvm_hardware_board_base_pic_bus *master;
    nxvm_hardware_board_base_pic_bus *slave;
    if (out_master == LIB_NULL || out_slave == LIB_NULL || out_master == out_slave ||
        machine == LIB_NULL || (topology != NXVM_HARDWARE_BOARD_BASE_PIC_TOPOLOGY_CASCADED &&
        topology != NXVM_HARDWARE_BOARD_BASE_PIC_TOPOLOGY_SINGLE)) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    *out_master = *out_slave = LIB_NULL;
    master = lib_allocate_zero(2u, sizeof(*master));
    if (master == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    slave = master + 1;
    master->master = slave->master = master;
    master->slave = slave->slave = slave;
    status = nxvm_hardware_chips_pic8259_create(LIB_TRUE, &master->device);
    if (status == LIB_STATUS_OK) status = nxvm_hardware_chips_pic8259_create(LIB_FALSE, &slave->device);
    if (status != LIB_STATUS_OK) {
        nxvm_hardware_board_base_pic_finalize(master, slave);
        return status;
    }
    count = topology == NXVM_HARDWARE_BOARD_BASE_PIC_TOPOLOGY_CASCADED ? 4u : 2u;
    for (index = 0u; index < count; ++index) {
        nxvm_hardware_board_base_pic_bus *bus = index < 2u ? master : slave;
        lib_u16 address = (lib_u16)((index < 2u ? 0x20u : 0xa0u) + (index & 1u));
        routes[index] = (x86_core_base_machine_port_route) {address, nxvm_hardware_board_base_pic_bus_read,
            nxvm_hardware_board_base_pic_bus_write, bus, LIB_FALSE, 0u};
    }
    status = x86_core_base_machine_install_port_routes(machine, routes, count);
    if (status != LIB_STATUS_OK) {
        nxvm_hardware_board_base_pic_finalize(master, slave);
        return status;
    }
    *out_master = master;
    *out_slave = slave;
    return LIB_STATUS_OK;
}

void nxvm_hardware_board_base_pic_reset(nxvm_hardware_board_base_pic_bus *master, nxvm_hardware_board_base_pic_bus *slave)
{
    if (master == LIB_NULL || slave == LIB_NULL) return;
    if (master->io) nxvm_hardware_board_base_io_apic_reset(master->io);
    nxvm_hardware_chips_pic8259_reset(master->device);
    nxvm_hardware_chips_pic8259_reset(slave->device);
    nxvm_hardware_board_base_pic_refresh(master, slave);
}

void nxvm_hardware_board_base_pic_finalize(nxvm_hardware_board_base_pic_bus *master, nxvm_hardware_board_base_pic_bus *slave)
{
    nxvm_hardware_board_base_pic_irq_source *source;
    if (master != LIB_NULL) {
        while ((source = master->sources) != LIB_NULL) {
            master->sources = source->next;
            lib_release(source);
        }
        lib_release(master->io);
        nxvm_hardware_chips_pic8259_destroy(master->device);
        master->device = LIB_NULL;
    }
    if (slave != LIB_NULL) {
        nxvm_hardware_chips_pic8259_destroy(slave->device);
        slave->device = LIB_NULL;
    }
    lib_release(master);
}

void nxvm_hardware_board_base_pic_set_irq_timing(nxvm_hardware_board_base_pic_bus *master,
    nxvm_hardware_board_base_pic_bus *slave, const nxvm_hardware_board_base_pic_irq_timing *timing)
{
    if (master == LIB_NULL || slave == LIB_NULL || timing == LIB_NULL) return;
    nxvm_hardware_chips_pic8259_set_irq_timing(master->device, timing->unmask_delivery_ticks);
    nxvm_hardware_chips_pic8259_set_irq_timing(slave->device, timing->unmask_delivery_ticks + 8u);
}

void nxvm_hardware_board_base_pic_advance(nxvm_hardware_board_base_pic_bus *master,
    nxvm_hardware_board_base_pic_bus *slave, lib_u64 elapsed_ticks)
{
    if (master == LIB_NULL || slave == LIB_NULL) return;
    nxvm_hardware_chips_pic8259_advance(master->device, elapsed_ticks);
    if (nxvm_hardware_chips_pic8259_advance(slave->device, elapsed_ticks))
        slave->refresh_due = LIB_TRUE;
}

lib_status nxvm_hardware_board_base_pic_ticks_until_event(const nxvm_hardware_board_base_pic_bus *master,
    const nxvm_hardware_board_base_pic_bus *slave, lib_u64 *out_ticks)
{
    lib_u64 first;
    lib_u64 second;
    lib_status first_status;
    lib_status second_status;
    if (master == LIB_NULL || slave == LIB_NULL || out_ticks == LIB_NULL) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    first_status = nxvm_hardware_chips_pic8259_ticks_until_event(master->device, &first);
    second_status = nxvm_hardware_chips_pic8259_ticks_until_event(slave->device, &second);
    if (first_status != LIB_STATUS_OK && second_status != LIB_STATUS_OK) {
        return LIB_STATUS_INVALID_STATE;
    }
    *out_ticks = first_status != LIB_STATUS_OK ? second :
        (second_status == LIB_STATUS_OK && second < first ? second : first);
    return LIB_STATUS_OK;
}

lib_status nxvm_hardware_board_base_pic_irq_source_bind(nxvm_hardware_board_base_pic_irq_source **out_source,
    nxvm_hardware_board_base_pic_bus *master, nxvm_hardware_board_base_pic_bus *slave, lib_u8 irq_id)
{
    nxvm_hardware_board_base_pic_irq_source *source;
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

lib_bool nxvm_hardware_board_base_pic_irq_source_is_asserted(const nxvm_hardware_board_base_pic_irq_source *source)
{
    return source != LIB_NULL && source->asserted;
}

void nxvm_hardware_board_base_pic_irq_source_assert(nxvm_hardware_board_base_pic_irq_source *source)
{
    nxvm_hardware_board_base_pic_bus *bus;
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
        nxvm_hardware_board_base_io_apic_line(source->master->io, source->irq, LIB_TRUE);
    nxvm_hardware_chips_pic8259_set_inputs(bus->device, bus->levels, edge, 0u);
    nxvm_hardware_board_base_pic_refresh(source->master, source->slave);
}

void nxvm_hardware_board_base_pic_irq_source_deassert(nxvm_hardware_board_base_pic_irq_source *source)
{
    nxvm_hardware_board_base_pic_bus *bus;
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
        nxvm_hardware_board_base_io_apic_line(source->master->io, source->irq, LIB_FALSE);
    nxvm_hardware_board_base_pic_refresh(source->master, source->slave);
}

void nxvm_hardware_board_base_pic_timer_output(void *owner, lib_u8 asserted)
{
    if (asserted) nxvm_hardware_board_base_pic_irq_source_assert(owner);
    else nxvm_hardware_board_base_pic_irq_source_deassert(owner);
}

lib_u8 nxvm_hardware_board_base_pic_scan_interrupt(nxvm_hardware_board_base_pic_bus *master,
    nxvm_hardware_board_base_pic_bus *slave)
{
    nxvm_hardware_chips_pic8259_request request;
    if (master == LIB_NULL || slave == LIB_NULL) return LIB_FALSE;
    if (master->io && nxvm_hardware_board_base_io_apic_isolated(master->io)) return LIB_FALSE;
    if (nxvm_hardware_chips_pic8259_select(master->device, &request) != LIB_STATUS_OK) return LIB_FALSE;
    return !request.cascade ||
        nxvm_hardware_chips_pic8259_select(slave->device, &request) == LIB_STATUS_OK;
}

lib_u8 nxvm_hardware_board_base_pic_peek_interrupt(nxvm_hardware_board_base_pic_bus *master,
    nxvm_hardware_board_base_pic_bus *slave)
{
    nxvm_hardware_chips_pic8259_request request;
    if (master == LIB_NULL || slave == LIB_NULL ||
        nxvm_hardware_chips_pic8259_select(master->device, &request) != LIB_STATUS_OK) return 0u;
    if (request.cascade &&
        nxvm_hardware_chips_pic8259_select(slave->device, &request) != LIB_STATUS_OK) return 0u;
    return request.vector;
}

lib_u8 nxvm_hardware_board_base_pic_get_interrupt(nxvm_hardware_board_base_pic_bus *master,
    nxvm_hardware_board_base_pic_bus *slave)
{
    nxvm_hardware_chips_pic8259_request request;
    if (master == LIB_NULL || slave == LIB_NULL) return 0u;
    request = nxvm_hardware_chips_pic8259_acknowledge(master->device);
    if (request.cascade) {
        request = nxvm_hardware_chips_pic8259_acknowledge(slave->device);
        nxvm_hardware_board_base_pic_refresh(master, slave);
    }
    return request.vector;
}
