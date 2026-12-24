#include "video_topology_fixture_interface.h"
#include "../composition/composition_fixture_interface.h"
#include "nxvm-hardware/board-base/machine_board_state.h"
#include "nxvm-hardware/board-base/vadp.h"

lib_bool nxvm_hardware_test_board_base_support_video_aperture_mismatch(nxvm_hardware_board_base_state *board,
    lib_bool expected)
{
    return !!nxvm_hardware_chips_video_ega_aperture_contains(board->shared_vadp->chip,
        0xa0000u, 1u) != expected;
}

lib_i32 nxvm_hardware_test_board_base_support_video_cga_ports(x86_core_base_machine_context *machine)
{
    return (nxvm_hardware_test_board_base_composition_port_accepts_read(machine, 0x03d4u) << 1) |
        (nxvm_hardware_test_board_base_composition_port_accepts_read(machine, 0x03d8u) << 2) |
        (nxvm_hardware_test_board_base_composition_port_accepts_read(machine, 0x03d9u) << 3) |
        (!nxvm_hardware_test_board_base_composition_port_accepts_write(machine, 0x03d8u) << 4) |
        (!nxvm_hardware_test_board_base_composition_port_accepts_read(machine, 0x03dau) << 5) |
        (nxvm_hardware_test_board_base_composition_port_accepts_write(machine, 0x03c0u) << 6) |
        (nxvm_hardware_test_board_base_composition_port_accepts_read(machine, 0x03c4u) << 7) |
        (nxvm_hardware_test_board_base_composition_port_accepts_write(machine, 0x03cfu) << 8);
}

lib_i32 nxvm_hardware_test_board_base_support_video_ega_ports(x86_core_base_machine_context *machine)
{
    return (!nxvm_hardware_test_board_base_composition_port_accepts_write(machine, 0x03c0u) << 1) |
        (!nxvm_hardware_test_board_base_composition_port_accepts_read(machine, 0x03d8u) << 2) |
        (!nxvm_hardware_test_board_base_composition_port_accepts_read(machine, 0x03d9u) << 3) |
        (nxvm_hardware_test_board_base_composition_port_accepts_read(machine, 0x03c4u) << 4) |
        (nxvm_hardware_test_board_base_composition_port_accepts_read(machine, 0x03c5u) << 5) |
        (nxvm_hardware_test_board_base_composition_port_accepts_read(machine, 0x03ceu) << 6) |
        (nxvm_hardware_test_board_base_composition_port_accepts_read(machine, 0x03cfu) << 7) |
        (nxvm_hardware_test_board_base_composition_port_accepts_read(machine, 0x03c1u) << 8) |
        (nxvm_hardware_test_board_base_composition_port_accepts_read(machine, 0x03c0u) << 9);
}
