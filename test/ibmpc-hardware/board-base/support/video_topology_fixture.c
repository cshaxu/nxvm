#include "video_topology_fixture_interface.h"
#include "../composition/composition_fixture_interface.h"
#include "ibmpc-hardware/board-base/machine_board_state.h"
#include "ibmpc-hardware/board-base/vadp.h"

lib_bool ibmpc_hardware_test_board_base_support_video_aperture_mismatch(ibmpc_hardware_board_base_state *board,
    lib_bool expected)
{
    return !!ibmpc_hardware_chips_video_ega_aperture_contains(board->shared_vadp->chip,
        0xa0000u, 1u) != expected;
}

lib_i32 ibmpc_hardware_test_board_base_support_video_cga_ports(x86_core_base_machine_context *machine)
{
    return (ibmpc_hardware_test_board_base_composition_port_accepts_read(machine, 0x03d4u) << 1) |
        (ibmpc_hardware_test_board_base_composition_port_accepts_read(machine, 0x03d8u) << 2) |
        (ibmpc_hardware_test_board_base_composition_port_accepts_read(machine, 0x03d9u) << 3) |
        (!ibmpc_hardware_test_board_base_composition_port_accepts_write(machine, 0x03d8u) << 4) |
        (!ibmpc_hardware_test_board_base_composition_port_accepts_read(machine, 0x03dau) << 5) |
        (ibmpc_hardware_test_board_base_composition_port_accepts_write(machine, 0x03c0u) << 6) |
        (ibmpc_hardware_test_board_base_composition_port_accepts_read(machine, 0x03c4u) << 7) |
        (ibmpc_hardware_test_board_base_composition_port_accepts_write(machine, 0x03cfu) << 8);
}

lib_i32 ibmpc_hardware_test_board_base_support_video_ega_ports(x86_core_base_machine_context *machine)
{
    return (!ibmpc_hardware_test_board_base_composition_port_accepts_write(machine, 0x03c0u) << 1) |
        (!ibmpc_hardware_test_board_base_composition_port_accepts_read(machine, 0x03d8u) << 2) |
        (!ibmpc_hardware_test_board_base_composition_port_accepts_read(machine, 0x03d9u) << 3) |
        (ibmpc_hardware_test_board_base_composition_port_accepts_read(machine, 0x03c4u) << 4) |
        (ibmpc_hardware_test_board_base_composition_port_accepts_read(machine, 0x03c5u) << 5) |
        (ibmpc_hardware_test_board_base_composition_port_accepts_read(machine, 0x03ceu) << 6) |
        (ibmpc_hardware_test_board_base_composition_port_accepts_read(machine, 0x03cfu) << 7) |
        (ibmpc_hardware_test_board_base_composition_port_accepts_read(machine, 0x03c1u) << 8) |
        (ibmpc_hardware_test_board_base_composition_port_accepts_read(machine, 0x03c0u) << 9);
}
