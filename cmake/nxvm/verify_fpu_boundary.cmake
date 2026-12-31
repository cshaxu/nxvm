if(NOT DEFINED PROJECT_SOURCE_DIR)
    message(FATAL_ERROR "PROJECT_SOURCE_DIR is required")
endif()

file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-soft/fpu/fpu.c" fpu_source)

string(REGEX MATCH "(^|[^A-Za-z0-9_])(float|double)([^A-Za-z0-9_]|$)"
    host_floating_point "${fpu_source}")
if(host_floating_point)
    message(FATAL_ERROR "FPU must not use host floating point: ${host_floating_point}")
endif()

string(REGEX MATCH "_Thread_local|static[ \t\r\n]+x86_core_base_machine_fpu[ \t*]+[A-Za-z_][A-Za-z0-9_]*[ \t]*[;=]"
    implicit_fpu_state "${fpu_source}")
if(implicit_fpu_state)
    message(FATAL_ERROR "FPU has implicit state: ${implicit_fpu_state}")
endif()

file(GLOB_RECURSE consumers
    "${PROJECT_SOURCE_DIR}/src/app-default/*.c"
    "${PROJECT_SOURCE_DIR}/src/app-5170/*.c"
    "${PROJECT_SOURCE_DIR}/src/app-5160/*.c"
    "${PROJECT_SOURCE_DIR}/src/app-default/*.h"
    "${PROJECT_SOURCE_DIR}/src/app-5170/*.h"
    "${PROJECT_SOURCE_DIR}/src/app-5160/*.h"
    "${PROJECT_SOURCE_DIR}/test/app-default/*.c"
    "${PROJECT_SOURCE_DIR}/test/app-5170/*.c"
    "${PROJECT_SOURCE_DIR}/test/app-5160/*.c"
    "${PROJECT_SOURCE_DIR}/test/app-default/*.h"
    "${PROJECT_SOURCE_DIR}/test/app-5170/*.h"
    "${PROJECT_SOURCE_DIR}/test/app-5160/*.h"
    "${PROJECT_SOURCE_DIR}/src/x86-core-soft/machine/*.c"
    "${PROJECT_SOURCE_DIR}/src/x86-core-base/machine/*.c"
    "${PROJECT_SOURCE_DIR}/src/x86-core-soft/machine/*.h"
    "${PROJECT_SOURCE_DIR}/src/x86-core-base/machine/*.h"
    "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/*.c"
    "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-base/*.h"
    "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-at/*.c"
    "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-at/*.h"
    "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-xt/*.c"
    "${PROJECT_SOURCE_DIR}/src/ibmpc-hardware/board-xt/*.h"
    "${PROJECT_SOURCE_DIR}/test/x86-core-soft/machine/*.c"
    "${PROJECT_SOURCE_DIR}/test/x86-core-base/machine/*.c"
    "${PROJECT_SOURCE_DIR}/test/x86-core-soft/machine/*.h"
    "${PROJECT_SOURCE_DIR}/test/x86-core-base/machine/*.h"
    "${PROJECT_SOURCE_DIR}/test/ibmpc-hardware/board-base/*.c"
    "${PROJECT_SOURCE_DIR}/test/ibmpc-hardware/board-base/*.h"
    "${PROJECT_SOURCE_DIR}/test/ibmpc-hardware/board-at/*.c"
    "${PROJECT_SOURCE_DIR}/test/ibmpc-hardware/board-at/*.h"
    "${PROJECT_SOURCE_DIR}/test/ibmpc-hardware/board-xt/*.c"
    "${PROJECT_SOURCE_DIR}/test/ibmpc-hardware/board-xt/*.h")
foreach(path IN LISTS consumers)
    file(READ "${path}" consumer)
    if(consumer MATCHES "x86-core-soft/fpu/fpu\\.h" OR
       consumer MATCHES "app-default/devices/fpu" OR
       consumer MATCHES "fpu[ \t]*->[ \t]*(busy|profile|registers|completion_remaining_ticks)" OR
       consumer MATCHES "fpu[ \t]*\\.")
        message(FATAL_ERROR "Private or retired FPU boundary in ${path}")
    endif()
endforeach()

message(STATUS "core FPU boundary: OK")
