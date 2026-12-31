if(NOT DEFINED PROJECT_SOURCE_DIR)
    message(FATAL_ERROR "PROJECT_SOURCE_DIR is required")
endif()

file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/chips/video/video.c" vadp_source)
file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-base/machine/memory.c" memory_source)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/pc_at_profile.c"
    profile_source)
file(READ "${PROJECT_SOURCE_DIR}/src/app-default/machine_config.c"
    profile_definition)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-at/wiring.c" at_wiring)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/machine_plan.c" machine_plan_source)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/machine_display.c" machine_display_source)

if(vadp_source MATCHES "#include[ \t]+\"(vm/|vdm/|ibmpc-hardware/platform/|ibmpc-machine/backend/)")
    message(FATAL_ERROR "VADP imports a product or platform owner")
endif()
if(memory_source MATCHES "EGA_APERTURE|SEQUENCER|VADP")
    message(FATAL_ERROR "RAM acquired video-controller policy")
endif()

foreach(required IN ITEMS
    "IBMPC_HARDWARE_BOARD_AT_DEVICE_VADP_SEQUENCER"
    "0x03c4u"
    "0x03c5u"
    "IBMPC_HARDWARE_BOARD_BASE_VADP_EGA_APERTURE_BASE")
    set(source_text "${profile_definition}\n${at_wiring}")
    string(FIND "${source_text}" "${required}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "profile/composition binding is missing ${required}")
    endif()
endforeach()

string(FIND "${profile_source}" "topology.display = (ibmpc_hardware_board_base_display_config)" position)
if(position EQUAL -1)
    message(FATAL_ERROR "profile resolver does not publish its display plan")
endif()
string(FIND "${machine_plan_source}" "topology->display_present" display_present_position)
string(FIND "${machine_display_source}" "ibmpc_hardware_board_base_configure_display(" configure_display_position)
if(display_present_position EQUAL -1 OR configure_display_position EQUAL -1)
    message(FATAL_ERROR "Core plan materialization is missing ibmpc_hardware_board_base_configure_display")
endif()

message("EGA-SEQUENCER:BOUNDARY:OK")
