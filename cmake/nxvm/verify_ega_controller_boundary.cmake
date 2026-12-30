if(NOT DEFINED PROJECT_SOURCE_DIR)
    message(FATAL_ERROR "PROJECT_SOURCE_DIR is required")
endif()

file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/chips/video/video.c" vadp_source)
file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-base/machine/memory.c" memory_source)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/pc_at_profile.c"
    profile_source)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-at/wiring.c" at_wiring)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/machine_plan.c" machine_plan_source)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/machine_display.c" machine_display_source)

if(vadp_source MATCHES "#include[ \t]+\"(vm/|vdm/|ibmpc-hardware/platform/|ibmpc-machine/backend/)")
    message(FATAL_ERROR "VADP imports a product or platform owner")
endif()
if(memory_source MATCHES "GRAPHICS_REGISTER|ATTRIBUTE_REGISTER|VADP_PORT")
    message(FATAL_ERROR "RAM acquired graphics-controller policy")
endif()

foreach(required IN ITEMS
    "IBMPC_HARDWARE_BOARD_AT_DEVICE_VADP_GRAPHICS"
    "IBMPC_HARDWARE_BOARD_AT_DEVICE_VADP_ATTRIBUTE"
    "0x03ceu"
    "0x03cfu"
    "0x03c0u")
    set(source_text "${profile_source}\n${at_wiring}")
    string(FIND "${source_text}" "${required}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "profile/composition binding is missing ${required}")
    endif()
endforeach()

# EGA indexed controls are write-only on this board.  Attribute-data reads
# remain a chip capability for VGA, but the EGA board intentionally does not
# register a 03C1 read direction.
string(FIND "${at_wiring}" "{ IBMPC_HARDWARE_BOARD_AT_DEVICE_VADP_ATTRIBUTE, 0x03c1u" attribute_read_position)
if(NOT attribute_read_position EQUAL -1)
    message(FATAL_ERROR "EGA board must not register an attribute-data read route")
endif()

string(FIND "${profile_source}" "topology.display = (ibmpc_hardware_board_base_display_config)" position)
if(position EQUAL -1)
    message(FATAL_ERROR "profile resolver does not publish its display plan")
endif()
string(FIND "${machine_plan_source}" "topology->display_present" display_present_position)
string(FIND "${machine_display_source}" "ibmpc_hardware_board_base_configure_display(" configure_display_position)
if(display_present_position EQUAL -1 OR configure_display_position EQUAL -1)
    message(FATAL_ERROR "Core plan materialization is missing ibmpc_hardware_board_base_configure_display")
endif()

message("EGA-CONTROLLER:BOUNDARY:OK")
