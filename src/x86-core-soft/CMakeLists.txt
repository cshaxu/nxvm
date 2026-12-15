cmake_minimum_required(VERSION 3.23)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(shared-x86-core-soft LANGUAGES C)
endif()
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()
if(NOT TARGET types)
    add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../lib" "${CMAKE_CURRENT_BINARY_DIR}/lib")
endif()
if(NOT TARGET x86-core-base)
    add_subdirectory(../x86-core-base x86-core-base)
endif()

add_library(x86-core-soft-fpu STATIC fpu/fpu.c)
target_include_directories(x86-core-soft-fpu PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/..")
target_link_libraries(x86-core-soft-fpu PUBLIC types x86-core-base)

add_library(x86-core-soft-cpu STATIC cpu/cpu.c cpu/cpu_bus.c cpu/cpu_instructions.c
    cpu/cpu_timing.c cpu/cpu_timing_model.c)
target_include_directories(x86-core-soft-cpu PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/..")
target_link_libraries(x86-core-soft-cpu PUBLIC types x86-core-base PRIVATE x86-core-soft-fpu)
if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
    # Retain the existing instruction unit's narrow historical exceptions.
    set_source_files_properties(cpu/cpu_instructions.c PROPERTIES
        COMPILE_OPTIONS "-Wno-unused-parameter;-Wno-unused-variable;-Wno-unused-but-set-variable;-Wno-unused-function;-Wno-empty-body")
endif()
get_target_property(x86_core_runtime_sources x86-core-base X86_CORE_RUNTIME_SOURCES)
set(x86_core_machine_sources
    ${x86_core_runtime_sources}
    machine/cpu_bus.c machine/debug.c
    machine/machine.c machine/machine_scheduler.c
    machine/retirement_observation_interface.c)
add_library(x86-core-machine STATIC ${x86_core_machine_sources})
target_include_directories(x86-core-machine PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/..")
target_link_libraries(x86-core-machine PUBLIC types x86-core-base x86-core-soft-cpu x86-core-soft-fpu)
target_compile_definitions(x86-core-machine PUBLIC
    X86_CORE_MACHINE_RUNTIME_TRACE_ENABLED=$<IF:$<CONFIG:Debug>,1,0>)

add_library(x86-core-machine-observable STATIC EXCLUDE_FROM_ALL ${x86_core_machine_sources})
target_include_directories(x86-core-machine-observable PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/..")
target_link_libraries(x86-core-machine-observable PUBLIC types x86-core-base x86-core-soft-cpu x86-core-soft-fpu)
target_compile_definitions(x86-core-machine-observable PUBLIC
    X86_CORE_MACHINE_RUNTIME_TRACE_ENABLED=1)

add_custom_target(x86-core-soft-verify
    COMMAND "${CMAKE_COMMAND}" -DCORPUS_ROOT=${CMAKE_CURRENT_SOURCE_DIR}
        -P "${CMAKE_CURRENT_SOURCE_DIR}/verify_manifest.cmake"
    COMMAND "${CMAKE_COMMAND}" -DCORPUS_ROOT=${CMAKE_CURRENT_SOURCE_DIR}
        -P "${CMAKE_CURRENT_SOURCE_DIR}/verify_corpus.cmake"
    VERBATIM)

set_property(TARGET x86-core-machine PROPERTY INTERFACE_X86_MACHINE_IMPLEMENTATION x86-core-machine)
set_property(TARGET x86-core-machine APPEND PROPERTY COMPATIBLE_INTERFACE_STRING X86_MACHINE_IMPLEMENTATION)
