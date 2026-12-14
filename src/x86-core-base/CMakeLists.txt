cmake_minimum_required(VERSION 3.23)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(shared-x86-core-base LANGUAGES C)
endif()
if(NOT TARGET types)
    add_subdirectory(../lib lib)
endif()
add_library(x86-core-base STATIC plan.c profile.c
    machine/clock.c machine/configuration.c machine/firmware_bus.c machine/port_map.c
    machine/memory.c machine/memory_routes.c machine/memory_rom.c)
# Compile once in the selected runtime with its observation policy.
set_property(TARGET x86-core-base PROPERTY X86_CORE_RUNTIME_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/machine/runtime.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/machine/debug.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/machine/scheduler.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/machine/transaction.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/machine/trace_interface.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/machine/machine_routes.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/machine/port_interface.c")
target_include_directories(x86-core-base PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/..")
target_link_libraries(x86-core-base PUBLIC types)
target_compile_features(x86-core-base PRIVATE c_std_11)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(x86-core-base PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
