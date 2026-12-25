cmake_minimum_required(VERSION 3.23)

option(EMULATOR_BUILD_RUNTIME "Build Machine, Session and product composition" ON)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(shared-emulator LANGUAGES C)
endif()
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()

if(NOT EMULATOR_BUILD_RUNTIME)
    add_subdirectory(product)
    return()
endif()
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(EMULATOR_LIB_ROOT "" CACHE PATH "Explicit path to the shared Lib corpus")
    if(NOT EXISTS "${EMULATOR_LIB_ROOT}/CMakeLists.txt")
        message(FATAL_ERROR "EMULATOR_LIB_ROOT must name the shared Lib corpus")
    endif()
    add_subdirectory("${EMULATOR_LIB_ROOT}" "${CMAKE_CURRENT_BINARY_DIR}/lib")
endif()
if(NOT TARGET kvm-session)
    add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../kvm" "${CMAKE_CURRENT_BINARY_DIR}/kvm")
endif()

add_subdirectory(control)
add_subdirectory(machine)
add_subdirectory(snapshot)
add_subdirectory(session)
add_subdirectory(product)

add_custom_target(emulator-verify
    COMMAND "${CMAKE_COMMAND}" -DEMULATOR_ROOT=${CMAKE_CURRENT_SOURCE_DIR}
        -P "${CMAKE_CURRENT_SOURCE_DIR}/verify_manifest.cmake"
    COMMAND "${CMAKE_COMMAND}" -DEMULATOR_ROOT=${CMAKE_CURRENT_SOURCE_DIR}
        -P "${CMAKE_CURRENT_SOURCE_DIR}/verify_corpus.cmake"
    VERBATIM)
