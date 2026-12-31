if(NOT DEFINED PROJECT_SOURCE_DIR)
    message(FATAL_ERROR "PROJECT_SOURCE_DIR is required")
endif()

file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/machine_plan.c" core_plan_source)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/machine_display.c" core_display_source)
file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-soft/machine/machine.h" machine_header)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/machine_board_state.h" board_header)
file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-soft/machine/machine_scheduler.c" scheduler_source)
file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-base/machine/scheduler.c" shared_scheduler)
string(APPEND scheduler_source "\n${shared_scheduler}")
if(machine_header MATCHES "ibmpc_hardware_board_base_vadp[ \t]+\\*?[ \t]*shared_vadp;" OR
    NOT board_header MATCHES "ibmpc_hardware_board_base_vadp[ \t]+\\*shared_vadp;" OR
    scheduler_source MATCHES "board->shared_vadp")
    message(FATAL_ERROR "VADP instance must have one board owner")
endif()
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/vadp.c" board_display_source)
set(core_source "${core_plan_source}${core_display_source}${board_display_source}")
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/machine_board_interface.h" core_header)
file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-base/machine/machine_interface.h" neutral_header)
foreach(operation IN ITEMS capture_display_snapshot observe_display_snapshot configure_display)
    foreach(source IN ITEMS core_display_source core_header)
        if(NOT "${${source}}" MATCHES
            "ibmpc_hardware_board_base_${operation}\\(const ibmpc_hardware_board_base_state \\*board,|ibmpc_hardware_board_base_${operation}\\(ibmpc_hardware_board_base_state \\*board,")
            message(FATAL_ERROR "Display operation must receive the actual board: ${operation}")
        endif()
    endforeach()
endforeach()
if(core_display_source MATCHES "app-default/devices/machine\\.h|->board|x86_core_base_machine_context \\*machine" OR
    NOT core_display_source MATCHES "x86_core_base_machine_configuration_is_open\\(board->core\\)" OR
    NOT core_display_source MATCHES "x86_core_base_machine_get_lifecycle\\(board->core," OR
    NOT neutral_header MATCHES "x86_core_base_machine_configuration_is_open\\(const x86_core_base_machine_context \\*machine\\)" OR
    machine_header MATCHES "x86_core_base_machine_configuration_is_open\\(")
    message(FATAL_ERROR "Display must use sole public Core guards without private-state recovery")
endif()
if(NOT core_plan_source MATCHES "ibmpc_hardware_board_base_configure_display\\(board," OR
    NOT core_plan_source MATCHES "ibmpc_hardware_board_base_plan_apply_topology\\(machine, board, plan\\)" OR
    core_plan_source MATCHES "->board")
    message(FATAL_ERROR "Topology must consume the constructed board rather than recover private state")
endif()
file(GLOB_RECURSE display_callers
    "${PROJECT_SOURCE_DIR}/src/app-default/*.c"
    "${PROJECT_SOURCE_DIR}/src/app-5170/*.c"
    "${PROJECT_SOURCE_DIR}/src/app-5160/*.c" "${PROJECT_SOURCE_DIR}/test/app-default/*.c"
    "${PROJECT_SOURCE_DIR}/test/app-5170/*.c"
    "${PROJECT_SOURCE_DIR}/test/app-5160/*.c"
    "${PROJECT_SOURCE_DIR}/src/x86-core-soft/machine/*.c"
    "${PROJECT_SOURCE_DIR}/src/x86-core-base/machine/*.c" "${PROJECT_SOURCE_DIR}/test/x86-core-soft/machine/*.c"
    "${PROJECT_SOURCE_DIR}/test/x86-core-base/machine/*.c"
    "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/*.c" "${PROJECT_SOURCE_DIR}/test/ibmpc-hardware/board-base/*.c"
    "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-at/*.c" "${PROJECT_SOURCE_DIR}/test/ibmpc-hardware/board-at/*.c"
    "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-xt/*.c" "${PROJECT_SOURCE_DIR}/test/ibmpc-hardware/board-xt/*.c")
foreach(caller IN LISTS display_callers)
    file(READ "${caller}" caller_source)
    if(caller_source MATCHES
        "core_machine_(capture_display_snapshot|observe_display_snapshot|configure_display)\\([ \t\r\n]*(session->x86_core_base_machine_context|machine->x86_core_base_machine_context|machine),")
        message(FATAL_ERROR "Display caller retains a Core receiver: ${caller}")
    endif()
endforeach()
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-machine/runtime/machine.c" machine_source)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/pc_at_profile.c"
    profile_source)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-machine/runtime/lifecycle.c" lifecycle_source)
file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-machine/runtime/display.c" display_source)

foreach(required IN ITEMS "ibmpc_hardware_board_base_display_config"
    "ibmpc_hardware_board_base_configure_display" "ibmpc_hardware_board_base_display_ports_are_vadp"
    "ibmpc_hardware_chips_video_configure_text_timing"
    "ibmpc_hardware_chips_video_configure_ega_sequencer"
    "ibmpc_hardware_chips_video_configure_ega_controllers")
    string(FIND "${core_source}" "${required}" core_position)
    string(FIND "${core_header}" "${required}" header_position)
    if(core_position EQUAL -1 AND header_position EQUAL -1)
        message(FATAL_ERROR "core display authority is incomplete: ${required}")
    endif()
endforeach()

string(FIND "${profile_source}" "topology.display = (ibmpc_hardware_board_base_display_config)" position)
if(position EQUAL -1)
    message(FATAL_ERROR "profile resolver does not publish display configuration in the Core plan")
endif()
string(FIND "${core_source}" "topology->display_present" display_present_position)
string(FIND "${core_source}" "ibmpc_hardware_board_base_configure_display(" configure_display_position)
if(display_present_position EQUAL -1 OR configure_display_position EQUAL -1)
    message(FATAL_ERROR "Core does not materialize the display plan")
endif()

foreach(forbidden IN ITEMS "core_machine_profile_binding_configure_"
    "core_machine_vadp_configure_" "ibmpc_hardware_chips_video_configure_" "x86_core_base_machine_install_port_provider")
    foreach(vm_source IN ITEMS
        "${PROJECT_SOURCE_DIR}/src/ibmpc-machine/runtime/machine.c"
        "${PROJECT_SOURCE_DIR}/src/ibmpc-machine/runtime/display.c")
        if(vm_source STREQUAL "${PROJECT_SOURCE_DIR}/src/ibmpc-machine/runtime/machine.c")
            set(vm_source_text "${machine_source}")
        else()
            set(vm_source_text "${display_source}")
        endif()
        string(FIND "${vm_source_text}" "${forbidden}" position)
        if(NOT position EQUAL -1)
            message(FATAL_ERROR "VM source retains display authority: ${vm_source}: ${forbidden}")
        endif()
    endforeach()
endforeach()

string(FIND "${lifecycle_source}" "ibmpc_machine_runtime_bind_display(machine)" position)
if(NOT position EQUAL -1)
    message(FATAL_ERROR "display provider is bound after core configuration")
endif()

message(STATUS "core display/port authority: OK")
