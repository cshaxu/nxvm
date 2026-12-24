cmake_minimum_required(VERSION 3.23)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(shared-x86-core-base LANGUAGES C)
endif()
if(NOT TARGET lib-types)
    add_subdirectory(../lib lib)
endif()
# Header-only CPU operations have no dependency on the Machine archive.
add_library(x86-core-base-headers INTERFACE)
target_include_directories(x86-core-base-headers INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/..")
target_link_libraries(x86-core-base-headers INTERFACE lib-types)
add_library(x86-core-base STATIC plan.c profile.c
    machine/clock.c machine/configuration.c machine/firmware_bus.c machine/port_map.c
    machine/memory.c machine/memory_routes.c machine/memory_rom.c)
# These two sources have no trace-policy branches. The trained / LTO
# Soft runtime still needs its own compile contract.
set(runtime_common "${CMAKE_CURRENT_SOURCE_DIR}/machine/debug.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/machine/transaction.c")
set_property(TARGET x86-core-base PROPERTY X86_CORE_RUNTIME_COMMON "${runtime_common}")
add_library(x86-core-runtime-common OBJECT EXCLUDE_FROM_ALL ${runtime_common})
target_link_libraries(x86-core-runtime-common PRIVATE lib-types)
target_include_directories(x86-core-runtime-common PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/..")
target_compile_features(x86-core-runtime-common PRIVATE c_std_11)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(x86-core-runtime-common PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
set_property(TARGET x86-core-base PROPERTY X86_CORE_RUNTIME_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/machine/runtime.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/machine/scheduler.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/machine/trace_interface.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/machine/machine_routes.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/machine/port_interface.c")
# Software profile counters include memory.c. Compile the same Base
# sources under a separate policy only when those counters are active.
set(base_targets x86-core-base)
if(REPOSITORY_BUILD_WHP AND REPOSITORY_CORE_PGO_DIRECTORY)
    get_target_property(base_sources x86-core-base SOURCES)
    add_library(x86-core-base-untrained STATIC ${base_sources})
    list(APPEND base_targets x86-core-base-untrained)
endif()
foreach(target IN LISTS base_targets)
    target_link_libraries(${target} PUBLIC x86-core-base-headers)
    target_compile_features(${target} PRIVATE c_std_11)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Werror)
    endif()
endforeach()
