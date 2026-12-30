# Derived from the owner-provided MyNES root CMake entry point.  The root
# repository has already configured C11 and the neutral Lib/Emulator corpora;
# this module owns only the MyNES product traversal.

if(DEFINED MYNES_EXPECTED_POINTER_SIZE AND
        NOT CMAKE_SIZEOF_VOID_P EQUAL MYNES_EXPECTED_POINTER_SIZE)
    message(FATAL_ERROR "Selected compiler does not match the requested MyNES architecture")
endif()

# Keep MyNES's standalone build diagnostics when it is configured as one
# product in this repository rather than as its former repository root.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

function(dll_nes_enable_strict_warnings target)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Werror)
    elseif(MSVC)
        target_compile_options(${target} PRIVATE /W4 /WX)
    endif()
endfunction()

add_subdirectory("${CMAKE_SOURCE_DIR}/src/dll-nes/core" dll-nes-core)
add_subdirectory("${CMAKE_SOURCE_DIR}/src/dll-nes/machine" dll-nes-machine)
add_subdirectory("${CMAKE_SOURCE_DIR}/src/dll-nes/product" dll-nes-product)
# Assertion expressions drive the Release test fixtures on every compiler.
if(MSVC)
    set(MYNES_TEST_ASSERTIONS /UNDEBUG)
else()
    set(MYNES_TEST_ASSERTIONS -UNDEBUG)
endif()
add_subdirectory("${CMAKE_SOURCE_DIR}/test/dll-nes/core" test-dll-nes-core)
add_subdirectory("${CMAKE_SOURCE_DIR}/test/dll-nes/machine" test-dll-nes-machine)
add_subdirectory("${CMAKE_SOURCE_DIR}/test/dll-nes/product" test-dll-nes-product)
add_subdirectory("${CMAKE_SOURCE_DIR}/test/dll-nes/integration" test-dll-nes-integration)
add_subdirectory("${CMAKE_SOURCE_DIR}/test/dll-nes/diagnostic" test-dll-nes-diagnostic)

# Imported MyNES test CMake owns direct CTest registration. Keep a
# product-local execution route without registering a second copy of those
# cases.
add_custom_target(dll-nes-test-unit-binaries)
foreach(mynes_test_directory IN ITEMS
    "${CMAKE_SOURCE_DIR}/test/dll-nes/core"
    "${CMAKE_SOURCE_DIR}/test/dll-nes/machine"
    "${CMAKE_SOURCE_DIR}/test/dll-nes/product")
    get_property(mynes_test_targets DIRECTORY "${mynes_test_directory}"
        PROPERTY BUILDSYSTEM_TARGETS)
    add_dependencies(dll-nes-test-unit-binaries ${mynes_test_targets})
endforeach()

add_custom_target(dll-nes-test-integration-binaries)
get_property(mynes_integration_test_targets DIRECTORY
    "${CMAKE_SOURCE_DIR}/test/dll-nes/integration" PROPERTY BUILDSYSTEM_TARGETS)
add_dependencies(dll-nes-test-integration-binaries ${mynes_integration_test_targets})

add_custom_target(dll-nes-test-diagnostic-binaries DEPENDS
    dll-nes-test-diagnostic-performance-probe dll-nes-test-diagnostic-controller-input-probe dll-nes-test-diagnostic-owner-rom-probe)

add_custom_target(dll-nes-test-binaries)
add_dependencies(dll-nes-test-binaries
    dll-nes-test-unit-binaries
    dll-nes-test-integration-binaries)

add_custom_target(dll-nes-test-run-unit
    COMMAND "${CMAKE_CTEST_COMMAND}" --test-dir "${CMAKE_BINARY_DIR}/.inventory/mynes"
        --output-on-failure --no-tests=error -L "^unit$" -R "^mynes\\.(core|machine|app)\\."
    DEPENDS dll-nes-test-unit-binaries
    COMMENT "Executing MyNES unit tests"
    VERBATIM)

add_custom_target(dll-nes-test-run-integration
    COMMAND "${CMAKE_CTEST_COMMAND}" --test-dir "${CMAKE_BINARY_DIR}/.inventory/mynes"
        --output-on-failure --no-tests=error -L "^integration$" -R "^mynes\\.integration\\."
    DEPENDS dll-nes-test-integration-binaries
    COMMENT "Executing MyNES integration tests"
    VERBATIM)

add_custom_target(dll-nes-test-run
    COMMAND "${CMAKE_CTEST_COMMAND}" --test-dir "${CMAKE_BINARY_DIR}/.inventory/mynes"
        --output-on-failure --no-tests=error -R "^mynes\\."
    DEPENDS dll-nes-test-binaries
    COMMENT "Executing MyNES product tests"
    VERBATIM)
