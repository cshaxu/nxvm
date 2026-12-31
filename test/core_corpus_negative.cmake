cmake_minimum_required(VERSION 3.23)
include("${CMAKE_CURRENT_LIST_DIR}/lib/support/verify_diagnostic.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../src/x86-core-base/verify_corpus.cmake")

# Exercise the real scanner without cloning a package or launching a compiler.
lib_test_verify("" x86_core_base_check_source probe.c [[#include "lib/types/scalar_interface.h"]])
lib_test_verify("Computed include" x86_core_base_check_source probe.c "#include HEADER")
lib_test_verify("Forbidden" x86_core_base_check_source probe.c [[#include "x86-core-soft/cpu/cpu_interface.h"]])
lib_test_verify("Forbidden" x86_core_base_check_source probe.c [[#include "ibmpc-machine/machine_interface.h"]])
lib_test_verify("Forbidden" x86_core_base_check_source probe.c "#include <windows.h>")
lib_test_verify("Raw scalar" x86_core_base_check_source probe.c "uint32_t value")
lib_test_verify("bypasses Types" x86_core_base_check_source probe.c "memcpy(a,b,n)")
lib_test_verify("bypasses Types" x86_core_base_check_source probe.c "Sleep(1)")
lib_test_verify("Noncanonical interface parameter order" x86_core_base_check_source probe_interface.h
    "void query(lib_u32 *out_value, lib_bool enable)")
set(targets "${core}")
lib_test_verify("Forbidden" lib_component_links probe.cmake x86_core_base_check_link
    "target_link_libraries(${core} PRIVATE app-runos)")
if(core STREQUAL "x86-core-base")
    lib_test_verify("cannot depend on Machine" x86_core_base_check_source cpu/probe.c
        [[#include "x86-core-base/machine/clock_interface.h"]])
    lib_test_verify("Forbidden" x86_core_base_check_source probe.c [[#include "x86-core-whp/observation_interface.h"]])
elseif(core STREQUAL "x86-core-whp")
    lib_test_verify("Forbidden" x86_core_base_check_source probe_interface.h "#include <winhvplatform.h>")
    lib_test_verify("Forbidden" x86_core_base_check_source probe.c [[#include "x86-core-base/machine/memory.h"]])
else()
    message(FATAL_ERROR "Unknown CPU corpus: ${core}")
endif()
message(STATUS "${core} corpus rejection cases passed")
