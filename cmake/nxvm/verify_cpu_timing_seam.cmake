if(NOT DEFINED PROJECT_SOURCE_DIR)
    message(FATAL_ERROR "PROJECT_SOURCE_DIR is required")
endif()

set(machine "${PROJECT_SOURCE_DIR}/src/x86-core-soft/machine/machine.c")
set(timing "${PROJECT_SOURCE_DIR}/src/x86-core-soft/cpu/cpu_timing.c")
set(execution "${PROJECT_SOURCE_DIR}/src/x86-core-soft/cpu/cpu_instructions.c")
foreach(path IN ITEMS "${machine}" "${timing}" "${execution}")
    if(NOT EXISTS "${path}")
        message(FATAL_ERROR "CPU timing seam input is missing: ${path}")
    endif()
endforeach()
file(READ "${machine}" machine_text)
file(READ "${timing}" timing_text)
file(READ "${execution}" execution_text)

function(cpu_timing_seam_require_count text pattern expected description)
    string(REGEX MATCHALL "${pattern}" matches "${text}")
    list(LENGTH matches count)
    if(NOT count EQUAL expected)
        message(FATAL_ERROR "CPU timing seam drift: ${description}; found ${count}")
    endif()
endfunction()

cpu_timing_seam_require_count("${machine_text}" "x86_core_soft_cpu_timing_select\\(" 0
    "machine.c must not reselect timing after interrupt entry")
cpu_timing_seam_require_count("${execution_text}" "x86_core_soft_cpu_timing_select\\(" 1
    "CPU execution must select retirement timing once")
cpu_timing_seam_require_count("${execution_text}" "static void x86_core_soft_cpu_execution_refresh_state\\(" 1
    "CPU must own one scoped execution body")
cpu_timing_seam_require_count("${execution_text}" "void x86_core_soft_cpu_execution_refresh\\(" 1
    "CPU must expose one refresh entry")
cpu_timing_seam_require_count("${execution_text}" "[ \t]x86_core_soft_cpu_execution_refresh_state\\(context\\)" 1
    "the refresh entry must invoke its execution body once")
if(NOT execution_text MATCHES
    "context->timing_bus_active = LIB_TRUE;[ \t\r\n]*x86_core_soft_cpu_execution_refresh_state\\(context\\);[ \t\r\n]*context->timing_bus_active = LIB_FALSE;")
    message(FATAL_ERROR "CPU refresh must bracket its sole execution body")
endif()
string(FIND "${execution_text}" "static void x86_core_soft_cpu_execution_refresh_state(" refresh_start)
string(FIND "${execution_text}" "void x86_core_soft_cpu_execution_refresh(" entry_start)
if(refresh_start LESS 0 OR entry_start LESS refresh_start)
    message(FATAL_ERROR "CPU scoped execution body/entry is missing or reordered")
endif()
math(EXPR refresh_length "${entry_start} - ${refresh_start}")
string(SUBSTRING "${execution_text}" ${refresh_start} ${refresh_length} refresh_text)
string(FIND "${refresh_text}" "x86_core_soft_cpu_timing_select(" timing_position)
string(FIND "${refresh_text}" "x86_core_soft_cpu_exec_int(context, retired_sx)" interrupt_position)
if(timing_position LESS 0 OR interrupt_position LESS timing_position)
    message(FATAL_ERROR "CPU timing must be selected before asynchronous interrupt entry")
endif()
cpu_timing_seam_require_count("${machine_text}" "x86_core_soft_machine_retirement_observation_publish\\(" 1
    "machine.c must have one raw retirement publication")
cpu_timing_seam_require_count("${timing_text}" "lib_i32 x86_core_soft_cpu_timing_select\\(" 1
    "cpu_timing.c must own one selector")
cpu_timing_seam_require_count("${timing_text}"
    "context->timing_result.retirement_origin[ \t]*=[^=]" 3
    "cpu_timing.c owns candidate reset, successful origin and compatibility attribution")
cpu_timing_seam_require_count("${timing_text}"
    "context->timing_result.retirement_origin[ \t]*=[ \t\r\n]*X86_CORE_BASE_CPU_RETIREMENT_TIMING_ORIGIN_UNATTRIBUTED" 1
    "candidate admission must clear stale timing origin")
cpu_timing_seam_require_count("${refresh_text}"
    "context->timing_result = \\(x86_core_soft_cpu_timing_result\\) \\{0\\}" 2
    "execution scope and failed selection must clear the complete timing result")
string(FIND "${refresh_text}" "context->timing_result = (x86_core_soft_cpu_timing_result) {0}" clear_position)
string(FIND "${refresh_text}" "x86_core_soft_cpu_system_boundary(context)" boundary_position)
if(boundary_position LESS clear_position)
    message(FATAL_ERROR "Execution must clear timing before boundary handling")
endif()
cpu_timing_seam_require_count("${timing_text}"
    "context->timing_result.retirement_origin[ \t]*=[ \t]*origin" 1
    "successful selection must assign one final timing origin")
if("${timing_text}" MATCHES "machine->|#include \".*machine[.]h\"")
    message(FATAL_ERROR "CPU timing must own its result without a board-state dependency")
endif()
if("${timing_text}" MATCHES "external_cycle|dma_|READY|HOLD|prefetch")
    message(FATAL_ERROR "CPU timing seam drift: cpu_timing.c absorbed a board input")
endif()
if("${machine_text}" MATCHES "core_machine_instruction_cost\\(")
    message(FATAL_ERROR "CPU timing seam drift: legacy selector survived in machine.c")
endif()
message(STATUS "CPU timing selection/publication seam passed.")
