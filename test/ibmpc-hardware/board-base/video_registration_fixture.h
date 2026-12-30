#ifndef IBMPC_HARDWARE_TEST_BOARD_BASE_VIDEO_REGISTRATION_FIXTURE_H
#define IBMPC_HARDWARE_TEST_BOARD_BASE_VIDEO_REGISTRATION_FIXTURE_H
#include "ibmpc-hardware/board-base/vadp_interface.h"

/* Serialized test assertions at the video owner; Core remains opaque here. */
lib_i32 ibmpc_hardware_test_board_base_video_registration_initialize(ibmpc_hardware_board_base_vadp *adapter,
    x86_core_base_machine_context *machine, lib_status expected);
void ibmpc_hardware_test_board_base_video_registration_finalize(ibmpc_hardware_board_base_vadp *adapter);
lib_bool ibmpc_hardware_test_board_base_video_registration_unconfigured(const ibmpc_hardware_board_base_vadp *adapter);
lib_i32 ibmpc_hardware_test_board_base_video_registration_configure_rollback(ibmpc_hardware_board_base_vadp *adapter,
    const ibmpc_hardware_board_base_display_config *config, lib_status expected);
lib_i32 ibmpc_hardware_test_board_base_video_registration_initial_failure(ibmpc_hardware_board_base_vadp *adapter,
    x86_core_base_machine_context *machine);
lib_i32 ibmpc_hardware_test_board_base_video_registration_dependency_failure(ibmpc_hardware_board_base_vadp *adapter,
    const ibmpc_hardware_board_base_display_config *config, lib_bool reject_memory,
    lib_size port_count);
lib_i32 ibmpc_hardware_test_board_base_video_registration_routes(ibmpc_hardware_board_base_vadp *adapter);
#endif
