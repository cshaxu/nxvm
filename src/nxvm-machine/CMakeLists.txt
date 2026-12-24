cmake_minimum_required(VERSION 3.23)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(shared-nxvm-machine LANGUAGES C)
endif()
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()
if(NOT TARGET lib-types)
    add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../lib" "${CMAKE_CURRENT_BINARY_DIR}/lib")
endif()

get_filename_component(NXVM_SOURCE_ROOT "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)

if(NOT TARGET emulator-machine)
    add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../emulator" "${CMAKE_CURRENT_BINARY_DIR}/emulator")
endif()
if(NOT TARGET x86-debug-product-linear)
    add_subdirectory("${NXVM_SOURCE_ROOT}/x86-debug" "${CMAKE_CURRENT_BINARY_DIR}/x86-debug")
endif()
if(NOT TARGET nxvm-hardware-board-base)
    add_subdirectory("${NXVM_SOURCE_ROOT}/nxvm-hardware" "${CMAKE_CURRENT_BINARY_DIR}/nxvm-hardware")
endif()
if(NOT TARGET nxvm-hardware-adapter)
    message(FATAL_ERROR "nxvm-machine requires the hardware adapter")
endif()
add_library(nxvm-machine-media STATIC media/fdd.c media/hdd.c)
target_include_directories(nxvm-machine-media PUBLIC ${NXVM_SOURCE_ROOT})
target_link_libraries(nxvm-machine-media PUBLIC lib-types lib-storage)

add_library(nxvm-machine STATIC runtime/preparation.c runtime/debug.c
    runtime/pc_at_preparation.c runtime/executor_state.c runtime/debug_adapter.c
    runtime/display.c runtime/lifecycle.c runtime/machine.c runtime/control.c
    runtime/fault.c runtime/runner.c runtime/waiting.c runtime/machine_devices.c
    runtime/machine_info.c)
target_include_directories(nxvm-machine PUBLIC ${NXVM_SOURCE_ROOT})
target_link_libraries(nxvm-machine PUBLIC lib-types lib-base lib-storage kvm-types kvm-base emulator-machine
    nxvm-machine-media nxvm-hardware-adapter nxvm-hardware-board-base x86-core-machine-api PRIVATE x86-debug-product-linear)


add_custom_target(nxvm-machine-verify
    COMMAND "${CMAKE_COMMAND}" -DCORPUS_ROOT=${CMAKE_CURRENT_SOURCE_DIR}
        -P "${CMAKE_CURRENT_SOURCE_DIR}/verify_manifest.cmake"
    COMMAND "${CMAKE_COMMAND}" -DCORPUS_ROOT=${CMAKE_CURRENT_SOURCE_DIR}
        -P "${CMAKE_CURRENT_SOURCE_DIR}/verify_corpus.cmake"
    VERBATIM)
