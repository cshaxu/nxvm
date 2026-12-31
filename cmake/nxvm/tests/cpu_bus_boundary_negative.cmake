cmake_minimum_required(VERSION 3.23)
# Run the unmodified gate once, then exercise its exact per-file checks.
include("${CMAKE_CURRENT_LIST_DIR}/../verify_core_cpu_pic_authority.cmake")
include("${PROJECT_SOURCE_DIR}/test/lib/support/verify_diagnostic.cmake")

function(nxvm_probe_boundary check name source injection expected)
    if(NOT DEFINED ${source})
        message(FATAL_ERROR "Missing baseline input for ${name}")
    endif()
    if(injection MATCHES "^#include")
        set(contents "${injection}\n${${source}}")
    else()
        set(contents "${${source}}\n${injection}\n")
    endif()
    lib_test_verify("^${expected}: ${name}" ${check} "${name}")
endfunction()

# One dependency class for each selected CPU translation unit or header.
set(cpu_cases ${cpu_files})
list(REMOVE_ITEM cpu_cases cpu_trace.h)
set(tokens t_ram t_port core_machine_transaction firmware_interrupt software_interrupt
    ibmpc_hardware_board_base_pic_scan_interrupt
    [[#include "x86-core-soft/machine/machine.h"]]
    [[#include "outer/cpu_bus.h"]])
list(LENGTH cpu_cases count)
list(LENGTH tokens classes)
if(NOT count EQUAL classes)
    message(FATAL_ERROR "CPU negative matrix must pair every file with one dependency class")
endif()
foreach(name injection IN ZIP_LISTS cpu_cases tokens)
    if(injection MATCHES "^#include")
        set(expected "CPU imports outside its neutral boundary")
    elseif(injection MATCHES "^ibmpc_hardware_board_base_pic_")
        set(expected "CPU retains a concrete PIC dependency")
    else()
        set(expected "CPU retains a board or firmware dependency")
    endif()
    nxvm_probe_boundary(nxvm_check_cpu_source "${name}" "cpu_${name}" "${injection}" "${expected}")
endforeach()
message(STATUS "CPU bus boundary: baseline and eight orthogonal controls pass")

foreach(injection IN ITEMS "machine->executor_cpu.data.eax = 0;"
        "machine->executor_cpu_instructions.data.except = 0;"
        "machine->executor_cpu_execution.cpu = 0;"
        [[#include "x86-core-soft/cpu/cpu.h"]]
        [[#include "x86-core-soft/cpu/cpu_instructions.h"]])
    if(injection MATCHES "^#include")
        set(expected "Board imports private CPU layout")
    else()
        set(expected "Board bypasses copied CPU operations")
    endif()
    nxvm_probe_boundary(nxvm_check_board_source cpu_bus.c bus_source "${injection}" "${expected}")
endforeach()
message(STATUS "Board CPU observation boundary: five negative controls pass")

set(expected "Migrated board test bypasses CPU boundary")
nxvm_probe_boundary(nxvm_check_board_test board_lea_smoke.c test_board_lea_smoke.c
    "machine->executor_cpu.data.eax = 0;" "${expected}")
nxvm_probe_boundary(nxvm_check_board_test board_movx_smoke.c test_board_movx_smoke.c
    [[#include "support/machine_cpu_fixture.h"]] "${expected}")
nxvm_probe_boundary(nxvm_check_board_test board_bit_scan_smoke.c test_board_bit_scan_smoke.c
    [[#include "x86-core-soft/cpu/cpu.h"]] "${expected}")
nxvm_probe_boundary(nxvm_check_board_test board_bit_test_smoke.c test_board_bit_test_smoke.c
    [[#include "x86-core-soft/cpu/cpu_instructions.h"]] "${expected}")
message(STATUS "Migrated board tests: four dependency-class controls pass")
