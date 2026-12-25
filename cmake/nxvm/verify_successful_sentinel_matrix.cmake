if(NOT DEFINED PROJECT_SOURCE_DIR)
    message(FATAL_ERROR "PROJECT_SOURCE_DIR is required")
endif()
set(machine "${PROJECT_SOURCE_DIR}/src/x86-core-soft/machine/machine.c")
set(machine_model "${PROJECT_SOURCE_DIR}/src/x86-core-soft/cpu/cpu_timing_model.c")
set(timing "${PROJECT_SOURCE_DIR}/src/x86-core-soft/cpu/cpu_timing.c")
set(evidence "${PROJECT_SOURCE_DIR}/docs/nxvm/etc/evidence/t388-s2-successful-sentinel-matrix.md")
foreach(path IN ITEMS "${machine}" "${timing}" "${evidence}")
    if(NOT EXISTS "${path}")
        message(FATAL_ERROR "Successful-sentinel matrix input is missing: ${path}")
    endif()
endforeach()
file(READ "${machine}" machine_text)
file(READ "${machine_model}" machine_model_text)
set(machine_text "${machine_text}${machine_model_text}")
file(READ "${timing}" timing_text)
file(READ "${evidence}" evidence_text)
function(physical_timing_require text token)
    string(FIND "${text}" "${token}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "Successful-sentinel matrix drift: ${token}")
    endif()
endfunction()
foreach(token IN ITEMS
    "X86_CORE_SOFT_CPU_SOURCE_UNALLOCATED_TICKS"
    "x86_core_soft_cpu_timing_select"
    "x86_core_base_machine_publish_elapsed_ticks"
    "x86_core_soft_cpu_source_timing_lookup"
    "x86_core_soft_cpu_instruction_prefix_count(context, data)"
    "x86_core_soft_cpu_string_io_source_instruction_cost"
    "x86_core_soft_cpu_80286_source_instruction_cost"
    "case 0x0fu:"
    "case 0x62u:"
    "case 0x63u:"
    "case 0x8cu:"
    "case 0x8eu:"
    "case 0xc4u: case 0xc5u:"
    "x86_core_soft_cpu_80386_source_instruction_cost"
    "x86_core_soft_cpu_execution_preview_lexeme")
    physical_timing_require("${machine_text}${timing_text}" "${token}")
endforeach()
physical_timing_require("${evidence_text}" "core_machine_instruction_cost")
physical_timing_require("${evidence_text}" "M5:T388:S2:SUCCESSFUL-SENTINEL-MATRIX:OK")
message(STATUS "Successful-sentinel matrix passed.")
