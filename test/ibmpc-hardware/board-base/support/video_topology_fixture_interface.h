#ifndef IBMPC_HARDWARE_TEST_BOARD_BASE_SUPPORT_VIDEO_TOPOLOGY_FIXTURE_INTERFACE_H
#define IBMPC_HARDWARE_TEST_BOARD_BASE_SUPPORT_VIDEO_TOPOLOGY_FIXTURE_INTERFACE_H
#include "ibmpc-hardware/board-base/machine_board_interface.h"

lib_bool ibmpc_hardware_test_board_base_support_video_aperture_mismatch(ibmpc_hardware_board_base_state *board,
    lib_bool expected);

/* Operational bus probes. Reset before testing power-on display state. */
lib_i32 ibmpc_hardware_test_board_base_support_video_cga_ports(x86_core_base_machine_context *machine);
lib_i32 ibmpc_hardware_test_board_base_support_video_ega_ports(x86_core_base_machine_context *machine);
#endif
