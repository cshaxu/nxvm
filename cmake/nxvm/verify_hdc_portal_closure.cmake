if(NOT DEFINED PROJECT_SOURCE_DIR)
    message(FATAL_ERROR "PROJECT_SOURCE_DIR is required")
endif()

file(GLOB_RECURSE vm_sources
    "${PROJECT_SOURCE_DIR}/src/app-default/*.c"
    "${PROJECT_SOURCE_DIR}/src/app-default/*.h")
foreach(source IN LISTS vm_sources)
    file(READ "${source}" source_text)
    foreach(forbidden "firmware_portal" "qddisk" "int f4" "int f5")
        string(FIND "${source_text}" "${forbidden}" position)
        if(NOT position EQUAL -1)
            message(FATAL_ERROR "retired HDD portal residue: ${source}")
        endif()
    endforeach()
endforeach()

file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-machine/runtime/pc_at_preparation.c"
    profile_plan)
foreach(required "ibmpc_hardware_board_base_plan_configure_hdc")
    string(FIND "${profile_plan}" "${required}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "HDC plan submission missing: ${required}")
    endif()
endforeach()

file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/machine_plan.c" machine_plan)
foreach(required "ibmpc_hardware_board_base_configure_hdc")
    string(FIND "${machine_plan}" "${required}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "HDC Core plan application missing: ${required}")
    endif()
endforeach()

message(STATUS "HDC Core portal closure verified")
