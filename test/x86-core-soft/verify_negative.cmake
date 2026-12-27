cmake_minimum_required(VERSION 3.23)
if(NOT DEFINED CORPUS_ROOT OR NOT DEFINED PROBE_ROOT)
    message(FATAL_ERROR "CORPUS_ROOT and PROBE_ROOT required")
endif()
get_filename_component(CORPUS_ROOT "${CORPUS_ROOT}" ABSOLUTE)
get_filename_component(PROBE_ROOT "${PROBE_ROOT}" ABSOLUTE)
file(MAKE_DIRECTORY "${PROBE_ROOT}/cpu")
file(WRITE "${PROBE_ROOT}/CMakeLists.txt" "")
include("${CMAKE_CURRENT_LIST_DIR}/../lib/support/verify_diagnostic.cmake")
set(real_root "${CORPUS_ROOT}")
set(CORPUS_ROOT "${PROBE_ROOT}")
include("${real_root}/verify_corpus.cmake")
set(CORPUS_ROOT "${real_root}")

# Keep C semicolons intact across the variadic diagnostic helper.
function(x86_core_soft_test_probe)
    x86_core_soft_check_source("${owner}/probe.c" "${source}")
endfunction()
function(x86_core_soft_test_source owner source expected)
    lib_test_verify("${expected}" x86_core_soft_test_probe)
endfunction()
x86_core_soft_test_source(cpu "#include \"outer/probe_interface.h\"\n" "Forbidden x86-core-soft include")
x86_core_soft_test_source(cpu "#include COMPUTED_HEADER\n" "Computed include")
x86_core_soft_test_source(cpu "/* leading */ #include \"outer/probe_interface.h\"\n" "Forbidden x86-core-soft include")
x86_core_soft_test_source(cpu "void *p = malloc(1);\n" "Raw CRT/platform")
x86_core_soft_test_source(cpu "void *p = NULL;\n" "Raw CRT/platform")
x86_core_soft_test_source(cpu "void probe(void) { if (context->cpu_profile >= X86_CORE_BASE_CPU_PROFILE_80386) { X86_CORE_SOFT_CPU_ADV; } else { X86_CORE_SOFT_CPU_ADV; } }\n"
    "Redundant CPU advancement branch")
x86_core_soft_test_source(cpu "void probe(void) { if (profile >= X86_CORE_BASE_CPU_PROFILE_80386) return; }\n"
    "CPU profile ordinal is not a capability")
x86_core_soft_test_source(cpu "#include \"x86-core-base/machine/machine_interface.h\"\n"
    "CPU/FPU cannot depend on Machine")
x86_core_soft_test_source(cpu "#include \"x86-core-soft/fpu/fpu.h\"\n" "Private chip header")
file(MAKE_DIRECTORY "${PROBE_ROOT}/machine")
x86_core_soft_test_source(machine "#include \"x86-core-soft/cpu/cpu.h\"\n" "Private chip header")
function(x86_core_soft_test_expect_rejected marker)
    execute_process(COMMAND "${CMAKE_COMMAND}" "-DCORPUS_ROOT=${PROBE_ROOT}"
        -P "${CORPUS_ROOT}/verify_corpus.cmake" RESULT_VARIABLE result
        OUTPUT_VARIABLE output ERROR_VARIABLE error)
    if(result EQUAL 0 OR NOT "${output}${error}" MATCHES "${marker}")
        message(FATAL_ERROR "Expected ${marker}: ${output}${error}")
    endif()
endfunction()
file(WRITE "${PROBE_ROOT}/CMakeLists.txt" "target_link_libraries(x86-core-soft-cpu PRIVATE app-probe)\n")
x86_core_soft_test_expect_rejected("Forbidden x86-core-soft build dependency")
foreach(link IN ITEMS
        "target_link_libraries\n(x86-core-soft-cpu PRIVATE app-probe)"
        "target_link_libraries(x86-core-soft-fpu PRIVATE x86-core-soft-cpu)"
        "TARGET_LINK_LIBRARIES(x86-core-soft-cpu PRIVATE base)")
    file(WRITE "${PROBE_ROOT}/CMakeLists.txt" "${link}\n")
    x86_core_soft_test_expect_rejected("Forbidden x86-core-soft build dependency")
endforeach()
file(WRITE "${PROBE_ROOT}/CMakeLists.txt" "include(nested.cmake)\n")
file(WRITE "${PROBE_ROOT}/nested.cmake" "target_link_libraries(x86-core-soft-cpu PRIVATE lib-storage)\n")
x86_core_soft_test_expect_rejected("Forbidden x86-core-soft build dependency")
foreach(build IN ITEMS
        "LINK_LIBRARIES(storage)"
        "set_property(TARGET x86-core-soft-cpu APPEND PROPERTY LINK_LIBRARIES\n storage)"
        "set_target_properties(x86-core-soft-cpu PROPERTIES INTERFACE_LINK_LIBRARIES\n storage)")
    file(WRITE "${PROBE_ROOT}/nested.cmake" "${build}\n")
    x86_core_soft_test_expect_rejected("Use explicit x86-core-soft target_link_libraries")
endforeach()
file(REMOVE "${PROBE_ROOT}/nested.cmake")
file(WRITE "${PROBE_ROOT}/CMakeLists.txt" "")
file(WRITE "${PROBE_ROOT}/MANIFEST.sha256" "# sha256-manifest-v1\n")
execute_process(COMMAND "${CMAKE_COMMAND}" "-DCORPUS_ROOT=${PROBE_ROOT}"
    -P "${CORPUS_ROOT}/verify_manifest.cmake" RESULT_VARIABLE result
    OUTPUT_VARIABLE output ERROR_VARIABLE error)
if(result EQUAL 0 OR NOT "${output}${error}" MATCHES "manifest missing path")
    message(FATAL_ERROR "Unlisted source not rejected: ${output}${error}")
endif()
foreach(body IN ITEMS
        "x86_core_soft_cpu_execution_context_bind_profiles(cpu, profile, 0, 0, 0, timing)"
        "machine->cpu_profile = profile")
    file(WRITE "${PROBE_ROOT}/machine/probe.c" "${body};\n")
    execute_process(COMMAND "${CMAKE_COMMAND}" "-DMACHINE_TEST_ROOT=${PROBE_ROOT}/machine"
        -P "${CMAKE_CURRENT_LIST_DIR}/machine/verify_boundary.cmake"
        RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE error)
    if(result EQUAL 0 OR NOT "${output}${error}" MATCHES "Machine tests must use configured CPU profile")
        message(FATAL_ERROR "Machine profile bypass not rejected: ${output}${error}")
    endif()
endforeach()
file(REMOVE "${PROBE_ROOT}/machine/probe.c")
message(STATUS "x86-core-soft verifier negatives: OK")
