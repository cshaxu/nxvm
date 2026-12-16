cmake_minimum_required(VERSION 3.23)
include("${CMAKE_CURRENT_LIST_DIR}/index_compile_commands.cmake")

if(NOT DEFINED PROJECT_STRICT_CPU_SMOKE_INVENTORY_FILE OR
        NOT EXISTS "${PROJECT_STRICT_CPU_SMOKE_INVENTORY_FILE}")
    message(FATAL_ERROR "Strict CPU smoke inventory file is required.")
endif()
if(NOT DEFINED PROJECT_STRICT_CPU_SMOKE_NINJA OR
        NOT EXISTS "${PROJECT_STRICT_CPU_SMOKE_NINJA}")
    message(FATAL_ERROR "Strict CPU smoke Ninja executable is required.")
endif()

file(STRINGS "${PROJECT_STRICT_CPU_SMOKE_INVENTORY_FILE}" project_strict_cpu_inventory)
list(LENGTH project_strict_cpu_inventory project_strict_cpu_inventory_count)
if(NOT project_strict_cpu_inventory_count EQUAL 44)
    message(FATAL_ERROR "Strict CPU smoke audit requires exactly 44 inventory entries.")
endif()

set(project_strict_cpu_audited_targets)
set(project_strict_cpu_audited_sources)
foreach(project_strict_cpu_inventory_entry IN LISTS project_strict_cpu_inventory)
    string(REPLACE "|" ";" project_strict_cpu_inventory_fields
        "${project_strict_cpu_inventory_entry}")
    list(LENGTH project_strict_cpu_inventory_fields project_strict_cpu_field_count)
    if(NOT project_strict_cpu_field_count EQUAL 2)
        message(FATAL_ERROR "Malformed Strict CPU smoke inventory entry: ${project_strict_cpu_inventory_entry}")
    endif()
    list(GET project_strict_cpu_inventory_fields 0 project_strict_cpu_target)
    list(GET project_strict_cpu_inventory_fields 1 project_strict_cpu_source)

    list(FIND project_strict_cpu_audited_targets "${project_strict_cpu_target}" project_strict_cpu_target_index)
    list(FIND project_strict_cpu_audited_sources "${project_strict_cpu_source}" project_strict_cpu_source_index)
    if(NOT project_strict_cpu_target_index EQUAL -1 OR NOT project_strict_cpu_source_index EQUAL -1)
        message(FATAL_ERROR "Duplicate Strict CPU smoke inventory entry: ${project_strict_cpu_inventory_entry}")
    endif()
    list(APPEND project_strict_cpu_audited_targets "${project_strict_cpu_target}")
    list(APPEND project_strict_cpu_audited_sources "${project_strict_cpu_source}")
endforeach()

nxvm_index_compile_commands("${PROJECT_STRICT_CPU_SMOKE_NINJA}" ${project_strict_cpu_audited_targets})
foreach(target source IN ZIP_LISTS project_strict_cpu_audited_targets project_strict_cpu_audited_sources)
    nxvm_compile_flags("${target}" "${source}" missing)
    if(missing)
        message(FATAL_ERROR "Strict CPU smoke command lacks ${missing}: ${target} (${source})")
    endif()
endforeach()

message(STATUS "Strict CPU smoke command audit passed: 44 target-local compile commands.")
