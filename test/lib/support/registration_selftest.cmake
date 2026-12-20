if(NOT DEFINED TEST_WORK_DIR)
    message(FATAL_ERROR "TEST_WORK_DIR required")
endif()
set(root "${TEST_WORK_DIR}/registration")
file(MAKE_DIRECTORY "${root}")
file(WRITE "${root}/CMakeLists.txt" "cmake_minimum_required(VERSION 3.23)
project(registration NONE)
enable_testing()
include(\"${CMAKE_CURRENT_LIST_DIR}/register.cmake\")
include(\"${CMAKE_CURRENT_LIST_DIR}/verify_diagnostic.cmake\")
")

# Each child owns a separate CTest directory and exercises the same registration.
function(probe name labels expected)
    file(WRITE "${root}/${name}/CMakeLists.txt"
        "add_test(NAME lib.probe COMMAND \"${CMAKE_COMMAND}\" -E true)
set_tests_properties(lib.probe PROPERTIES LABELS \"${labels}\")
shared_verify(\"${expected}\" shared_verify_test_registration lib)
")
    file(APPEND "${root}/CMakeLists.txt" "add_subdirectory(${name})\n")
endfunction()
probe(unit "unit;lib" "")
probe(integration "integration;lib;native_audio" "")
probe(both "unit;integration;lib" "exactly one execution class")
probe(neither "lib" "exactly one execution class")
probe(desktop "unit;lib;desktop" "requires native session")
probe(audio "unit;lib;native_audio" "requires native session")
execute_process(COMMAND "${CMAKE_COMMAND}" -S "${root}" -B "${root}/build"
    COMMAND_ERROR_IS_FATAL ANY OUTPUT_QUIET)

# Retain a real configure failure after CMake expands a link variable.
file(APPEND "${root}/unit/CMakeLists.txt" [=[
add_library(probe INTERFACE)
set(dep app-softpc)
target_link_libraries(probe INTERFACE ${dep})
shared_verify_test_registration(lib)
]=])
execute_process(COMMAND "${CMAKE_COMMAND}" -S "${root}" -B "${root}/build"
    RESULT_VARIABLE result OUTPUT_QUIET ERROR_VARIABLE error)
if(result EQUAL 0 OR NOT error MATCHES "Outward test link")
    message(FATAL_ERROR "Expected configured link rejection: ${error}")
endif()
