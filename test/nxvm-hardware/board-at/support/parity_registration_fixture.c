#include "parity_registration_fixture_interface.h"
#include "x86-core-base/machine/port_interface.h"

static lib_bool nxvm_hardware_test_board_at_support_reject_ports;
static lib_bool nxvm_hardware_test_board_at_support_rejection_reached;

static lib_status nxvm_hardware_test_board_at_support_parity_test_ports(x86_core_base_machine_context *machine,
    const x86_core_base_machine_port_route *routes, lib_size count)
{
    if (nxvm_hardware_test_board_at_support_reject_ports) {
        nxvm_hardware_test_board_at_support_rejection_reached = count == 1u;
        return nxvm_hardware_test_board_at_support_rejection_reached ? LIB_STATUS_NO_MEMORY : LIB_STATUS_INTERNAL_ERROR;
    }
    return x86_core_base_machine_install_port_routes(machine, routes, count);
}

/* Exercise the actual AT parity cleanup after its memory registration. */
#define x86_core_base_machine_install_port_routes nxvm_hardware_test_board_at_support_parity_test_ports
#include "nxvm-hardware/board-at/parity.c"
#undef x86_core_base_machine_install_port_routes

void nxvm_hardware_test_board_at_support_at_parity_reject_ports(lib_bool reject)
{
    nxvm_hardware_test_board_at_support_reject_ports = reject;
    nxvm_hardware_test_board_at_support_rejection_reached = LIB_FALSE;
}

lib_bool nxvm_hardware_test_board_at_support_at_parity_rejection_reached(void)
{
    return nxvm_hardware_test_board_at_support_rejection_reached;
}
