#include "video_topology_fixture_interface.h"
#include "nxvm-hardware/board-base/machine_board_state.h"
#include "nxvm-hardware/board-base/vadp.h"

lib_bool nxvm_hardware_test_board_base_support_video_aperture_mismatch(nxvm_hardware_board_base_state *board,
    lib_bool expected)
{
    return !!x86_video_ega_aperture_contains(board->shared_vadp->chip,
        0xa0000u, 1u) != expected;
}
