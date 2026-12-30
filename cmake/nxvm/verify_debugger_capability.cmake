if(NOT DEFINED PROJECT_SOURCE_DIR)
    message(FATAL_ERROR "PROJECT_SOURCE_DIR is required")
endif()

file(GLOB_RECURSE debugger_sources
    "${PROJECT_SOURCE_DIR}/src/ibmpc-machine/runtime/*.[ch]"
    "${PROJECT_SOURCE_DIR}/src/ibmpc-machine/runtime/debug.[ch]")
foreach(source IN LISTS debugger_sources)
    file(READ "${source}" contents)
    foreach(forbidden "core_machine_debug_cpu_borrow"
            "core_machine_debug_cpu_instructions_borrow"
            "core_machine_debug_cpu_execution_borrow"
            "core_machine_debug_memory_borrow"
            "core_machine_debug_port_borrow"
            "core_machine_configuration_cpu_borrow"
            "core_machine_configuration_cpu_instructions_borrow")
        string(FIND "${contents}" "${forbidden}" found)
        if(NOT found EQUAL -1)
            message(FATAL_ERROR
                "Debugger raw borrow remains in ${source}: ${forbidden}")
        endif()
    endforeach()
endforeach()

file(READ "${PROJECT_SOURCE_DIR}/src/x86-core-base/machine/debug_interface.h" contract)
foreach(required "x86_core_base_machine_debug_capture_instruction_observation"
        "x86_core_base_machine_debug_read_register" "x86_core_base_machine_debug_patch_registers"
        "x86_core_base_machine_debug_read_linear" "x86_core_base_machine_debug_write_linear"
        "x86_core_base_machine_debug_read_real" "x86_core_base_machine_debug_write_real"
        "x86_core_base_machine_debug_read_port" "x86_core_base_machine_debug_write_port"
        "x86_core_base_machine_debug_set_watchpoint"
        "x86_core_base_machine_debug_clear_watchpoint")
    string(FIND "${contract}" "${required}" found)
    if(found EQUAL -1)
        message(FATAL_ERROR "Debugger capability is missing ${required}")
    endif()
endforeach()

message("DEBUGGER-CAPABILITY-STATIC:OK")
