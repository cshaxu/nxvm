if(NOT DEFINED PROJECT_SOURCE_DIR)
    message(FATAL_ERROR "PROJECT_SOURCE_DIR is required")
endif()

file(GLOB_RECURSE core_sources
    "${PROJECT_SOURCE_DIR}/src/x86-core-soft/machine/*.c"
    "${PROJECT_SOURCE_DIR}/src/x86-core-base/machine/*.c"
    "${PROJECT_SOURCE_DIR}/src/x86-core-soft/machine/*.h"
    "${PROJECT_SOURCE_DIR}/src/x86-core-base/machine/*.h"
    "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/*.c"
    "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/*.h"
    "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-at/*.c"
    "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-at/*.h"
    "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-xt/*.c"
    "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-xt/*.h")
foreach(source IN LISTS core_sources)
    file(READ "${source}" source_text)
    string(REGEX MATCH "#include[ \t]*[\"<](vm/|app-default/)" core_depends_on_vm
        "${source_text}")
    if(core_depends_on_vm)
        message(FATAL_ERROR "Core source depends on VM: ${source}")
    endif()
endforeach()

file(READ "${PROJECT_SOURCE_DIR}/src/ibmpc-machine/runtime/machine_devices.c"
    machine_devices)
foreach(forbidden "ibmpc_hardware_chips_rtc146818_create" "ibmpc_hardware_chips_rtc146818_reset"
        "ibmpc_hardware_chips_rtc146818_advance" "ibmpc_hardware_chips_rtc146818_destroy")
    string(FIND "${machine_devices}" "${forbidden}" position)
    if(NOT position EQUAL -1)
        message(FATAL_ERROR "VM device composition retains RTC state access: ${forbidden}")
    endif()
endforeach()

file(GLOB_RECURSE vm_sources
    "${PROJECT_SOURCE_DIR}/src/app-default/*.c"
    "${PROJECT_SOURCE_DIR}/src/app-5170/*.c"
    "${PROJECT_SOURCE_DIR}/src/app-5160/*.c"
    "${PROJECT_SOURCE_DIR}/src/app-default/*.h"
    "${PROJECT_SOURCE_DIR}/src/app-5170/*.h"
    "${PROJECT_SOURCE_DIR}/src/app-5160/*.h")
foreach(source IN LISTS vm_sources)
    file(READ "${source}" source_text)
    string(FIND "${source_text}" "x86_core_base_machine_run(" run_position)
    if(NOT run_position EQUAL -1 AND
        NOT source STREQUAL "${PROJECT_SOURCE_DIR}/src/ibmpc-machine/runtime/runner.c")
        message(FATAL_ERROR "VM-side CPU execution path: ${source}")
    endif()
endforeach()

message(STATUS "CORE-VM-PCAT-OWNERSHIP:OK")
