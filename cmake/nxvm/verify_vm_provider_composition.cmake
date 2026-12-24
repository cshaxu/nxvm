if(NOT DEFINED PROJECT_SOURCE_DIR)
    message(FATAL_ERROR "PROJECT_SOURCE_DIR is required")
endif()

set(session_dir "${PROJECT_SOURCE_DIR}/src/nxvm-machine/runtime")
set(devices "${session_dir}/machine_devices.c")
set(firmware "${PROJECT_SOURCE_DIR}/src/nxvm-hardware/board-base/pc_at_rom.c")
set(info "${session_dir}/machine_info.c")
set(factory "${PROJECT_SOURCE_DIR}/src/nxvm-product/composition/factory.c")

foreach(file IN ITEMS "${devices}" "${firmware}" "${info}"
    "${factory}")
    if(NOT EXISTS "${file}")
        message(FATAL_ERROR "missing provider composition source: ${file}")
    endif()
endforeach()

if(EXISTS "${session_dir}/providers.c" OR EXISTS "${session_dir}/providers.h"
    OR EXISTS "${session_dir}/provider.c")
    message(FATAL_ERROR "obsolete mixed providers source remains")
endif()

if(EXISTS "${session_dir}/provider_lifecycle.c" OR
    EXISTS "${session_dir}/provider_lifecycle.h")
    message(FATAL_ERROR "obsolete provider lifecycle forwarding layer remains")
endif()

message(STATUS "VM provider composition: OK")
