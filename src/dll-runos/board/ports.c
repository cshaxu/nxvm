#include "ports_interface.h"
#include "resources_interface.h"

static void dll_runos_board_update_irq(dll_runos_board_ports *ports)
{
    ports->active = ibmpc_hardware_chips_uart16550_next_event(ports->uart, &ports->remaining);
    if (ibmpc_hardware_chips_uart16550_out2(ports->uart) && ibmpc_hardware_chips_uart16550_irq(ports->uart))
        ibmpc_hardware_board_base_pic_irq_source_assert(ports->irq);
    else
        ibmpc_hardware_board_base_pic_irq_source_deassert(ports->irq);
}

void dll_runos_board_ports_advance(dll_runos_board_ports *ports, lib_u64 ticks)
{
    ibmpc_hardware_chips_uart16550_advance(ports->uart, ticks);
    dll_runos_board_update_irq(ports);
}

void dll_runos_board_ports_reset(dll_runos_board_ports *ports)
{
    if (ports->uart) {
        ibmpc_hardware_chips_uart16550_reset(ports->uart);
        dll_runos_board_update_irq(ports);
    }
    ports->data = 0u;
    ports->control = 0x0cu;
}

static lib_status dll_runos_board_read_port(void *owner, lib_u16 port, lib_u64 tick, lib_u32 *out)
{
    dll_runos_board_ports *ports = owner;
    (void)tick;
    switch (port) {
    case DLL_RUNOS_BOARD_LPT1: *out = ports->data; break;
    /* Pulled high inputs with BUSY inverted. No printer or ACK edge. */
    case DLL_RUNOS_BOARD_LPT1 + 1u: *out = 0x7fu; break;
    case DLL_RUNOS_BOARD_LPT1 + 2u: *out = ports->control | 0xe0u; break;
    default:
        *out = ibmpc_hardware_chips_uart16550_read(ports->uart, (lib_u8)(port - DLL_RUNOS_BOARD_COM1));
        dll_runos_board_update_irq(ports);
    }
    return LIB_STATUS_OK;
}

static lib_status dll_runos_board_write_port(void *owner, lib_u16 port, lib_u8 width, lib_u32 value)
{
    dll_runos_board_ports *ports = owner;
    if (width != 1u) return LIB_STATUS_UNSUPPORTED;
    switch (port) {
    case DLL_RUNOS_BOARD_LPT1: ports->data = (lib_u8)value; break;
    case DLL_RUNOS_BOARD_LPT1 + 1u: break;
    case DLL_RUNOS_BOARD_LPT1 + 2u: ports->control = (lib_u8)(value & 0x1fu); break;
    default:
        ibmpc_hardware_chips_uart16550_write(ports->uart, (lib_u8)(port - DLL_RUNOS_BOARD_COM1), (lib_u8)value);
        dll_runos_board_update_irq(ports);
    }
    return LIB_STATUS_OK;
}

void dll_runos_board_ports_destroy(dll_runos_board_ports *ports, x86_core_base_machine_context *core)
{
    x86_core_base_machine_remove_port_routes(core, ports);
    if (ports->uart) {
        ibmpc_hardware_board_base_pic_irq_source_deassert(ports->irq);
        ibmpc_hardware_chips_uart16550_destroy(ports->uart);
        ports->uart = LIB_NULL;
        ports->active = LIB_FALSE;
    }
}

lib_status dll_runos_board_ports_bind(dll_runos_board_ports *ports, const ibmpc_hardware_board_base_profile_services *services)
{
    static const x86_core_base_machine_port_provider provider = {dll_runos_board_read_port, dll_runos_board_write_port};
    lib_status status = LIB_STATUS_OK;
    if (ports->config.com1) {
        status = ibmpc_hardware_board_base_pic_irq_source_bind(&ports->irq,
            services->pic_master, services->pic_slave, DLL_RUNOS_BOARD_COM1_IRQ);
        if (status != LIB_STATUS_OK) return status;
        status = ibmpc_hardware_chips_uart16550_create(DLL_RUNOS_BOARD_TICKS_PER_SECOND, 1843200u, &ports->uart);
        if (status != LIB_STATUS_OK) return status;
        status = x86_core_base_machine_install_port_provider(services->core,
            DLL_RUNOS_BOARD_COM1, DLL_RUNOS_BOARD_COM1 + 7u, &provider, ports);
    }
    if (status == LIB_STATUS_OK && ports->config.lpt1)
        status = x86_core_base_machine_install_port_provider(services->core,
            DLL_RUNOS_BOARD_LPT1, DLL_RUNOS_BOARD_LPT1 + 2u, &provider, ports);
    if (status != LIB_STATUS_OK) dll_runos_board_ports_destroy(ports, services->core);
    return status;
}
