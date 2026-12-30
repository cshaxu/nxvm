cmake_minimum_required(VERSION 3.23)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(shared-ibmpc-machine LANGUAGES C)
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
if(NOT TARGET ibmpc-hardware-board-base)
    add_subdirectory("${NXVM_SOURCE_ROOT}/ibmpc-hardware" "${CMAKE_CURRENT_BINARY_DIR}/ibmpc-hardware")
endif()
if(NOT TARGET ibmpc-hardware-adapter)
    message(FATAL_ERROR "ibmpc-machine requires the hardware adapter")
endif()
add_library(ibmpc-machine-media STATIC media/fdd.c media/hdd.c)
target_include_directories(ibmpc-machine-media PUBLIC ${NXVM_SOURCE_ROOT})
target_link_libraries(ibmpc-machine-media PUBLIC lib-types lib-storage)

add_library(ibmpc-machine STATIC runtime/preparation.c runtime/debug.c
    runtime/pc_at_preparation.c runtime/executor_state.c runtime/debug_adapter.c
    runtime/display.c runtime/lifecycle.c runtime/machine.c runtime/control.c
    runtime/fault.c runtime/runner.c runtime/waiting.c runtime/machine_devices.c
    runtime/machine_info.c)
target_include_directories(ibmpc-machine PUBLIC ${NXVM_SOURCE_ROOT})
target_link_libraries(ibmpc-machine PUBLIC lib-types lib-base lib-storage kvm-types kvm-base emulator-machine
    ibmpc-machine-media ibmpc-hardware-adapter ibmpc-hardware-board-base x86-core-machine-api PRIVATE x86-debug-product-linear)

option(IBMPC_MACHINE_BUILD_BACKEND "Build the PC DLL composition library" ON)
if(IBMPC_MACHINE_BUILD_BACKEND)
    if(NOT TARGET ibmpc-product)
        add_subdirectory("${NXVM_SOURCE_ROOT}/ibmpc-product" "${CMAKE_CURRENT_BINARY_DIR}/ibmpc-product")
    endif()

    add_library(ibmpc-machine-backend-exact STATIC backend/exact.c)
    target_link_libraries(ibmpc-machine-backend-exact PRIVATE lib-types)

    add_library(ibmpc-machine-backend STATIC backend/extensions.c backend/factory.c backend/ini.c backend/startup.c)
    target_include_directories(ibmpc-machine-backend PUBLIC ${NXVM_SOURCE_ROOT})
    target_link_libraries(ibmpc-machine-backend PUBLIC ibmpc-machine ibmpc-product emulator-product lib-types lib-storage lib-base PRIVATE ibmpc-product-floppy)
endif()

add_custom_target(ibmpc-machine-verify
    COMMAND "${CMAKE_COMMAND}" -DCORPUS_ROOT=${CMAKE_CURRENT_SOURCE_DIR}
        -P "${CMAKE_CURRENT_SOURCE_DIR}/verify_manifest.cmake"
    COMMAND "${CMAKE_COMMAND}" -DCORPUS_ROOT=${CMAKE_CURRENT_SOURCE_DIR}
        -P "${CMAKE_CURRENT_SOURCE_DIR}/verify_corpus.cmake"
    VERBATIM)
