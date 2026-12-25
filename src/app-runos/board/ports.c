#include "ports_interface.h"
#include "resources_interface.h"

static void update_irq(runos_ports *ports)
{
    ports->active = nxvm_hardware_chips_uart16550_next_event(ports->uart, &ports->remaining);
    if (nxvm_hardware_chips_uart16550_out2(ports->uart) && nxvm_hardware_chips_uart16550_irq(ports->uart))
        nxvm_hardware_board_base_pic_irq_source_assert(ports->irq);
    else
        nxvm_hardware_board_base_pic_irq_source_deassert(ports->irq);
}

void runos_ports_advance(runos_ports *ports, lib_u64 ticks)
{
    nxvm_hardware_chips_uart16550_advance(ports->uart, ticks);
    update_irq(ports);
}

void runos_ports_reset(runos_ports *ports)
{
    nxvm_hardware_chips_uart16550_reset(ports->uart);
    update_irq(ports);
    ports->data = 0u;
    ports->control = 0x0cu;
}

static lib_status read_port(void *owner, lib_u16 port, lib_u64 tick, lib_u32 *out)
{
    runos_ports *ports = owner;
    (void)tick;
    switch (port) {
    case RUNOS_LPT1: *out = ports->data; break;
    /* Pulled high inputs with BUSY inverted. No printer or ACK edge. */
    case RUNOS_LPT1 + 1u: *out = 0x7fu; break;
    case RUNOS_LPT1 + 2u: *out = ports->control | 0xe0u; break;
    default:
        *out = nxvm_hardware_chips_uart16550_read(ports->uart, (lib_u8)(port - RUNOS_COM1));
        update_irq(ports);
    }
    return LIB_STATUS_OK;
}

static lib_status write_port(void *owner, lib_u16 port, lib_u8 width, lib_u32 value)
{
    runos_ports *ports = owner;
    if (width != 1u) return LIB_STATUS_UNSUPPORTED;
    switch (port) {
    case RUNOS_LPT1: ports->data = (lib_u8)value; break;
    case RUNOS_LPT1 + 1u: break;
    case RUNOS_LPT1 + 2u: ports->control = (lib_u8)(value & 0x1fu); break;
    default:
        nxvm_hardware_chips_uart16550_write(ports->uart, (lib_u8)(port - RUNOS_COM1), (lib_u8)value);
        update_irq(ports);
    }
    return LIB_STATUS_OK;
}

void runos_ports_destroy(runos_ports *ports, x86_core_base_machine_context *core)
{
    x86_core_base_machine_remove_port_routes(core, ports);
    nxvm_hardware_board_base_pic_irq_source_deassert(ports->irq);
    nxvm_hardware_chips_uart16550_destroy(ports->uart);
}

lib_status runos_ports_bind(runos_ports *ports, const nxvm_hardware_board_base_profile_services *services)
{
    static const x86_core_base_machine_port_provider provider = {read_port, write_port};
    lib_status status = nxvm_hardware_board_base_pic_irq_source_bind(&ports->irq,
        services->pic_master, services->pic_slave, RUNOS_COM1_IRQ);
    if (status != LIB_STATUS_OK) return status;
    status = nxvm_hardware_chips_uart16550_create(RUNOS_TICKS_PER_SECOND, 1843200u, &ports->uart);
    if (status != LIB_STATUS_OK) return status;
    status = x86_core_base_machine_install_port_provider(services->core,
        RUNOS_COM1, RUNOS_COM1 + 7u, &provider, ports);
    if (status == LIB_STATUS_OK)
        status = x86_core_base_machine_install_port_provider(services->core,
            RUNOS_LPT1, RUNOS_LPT1 + 2u, &provider, ports);
    if (status != LIB_STATUS_OK) runos_ports_destroy(ports, services->core);
    return status;
}
