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

function(app_nes_enable_strict_warnings target)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Werror)
    elseif(MSVC)
        target_compile_options(${target} PRIVATE /W4 /WX)
    endif()
endfunction()

add_subdirectory("${CMAKE_SOURCE_DIR}/src/app-nes/core" app-nes-core)
add_subdirectory("${CMAKE_SOURCE_DIR}/src/app-nes/machine" app-nes-machine)
add_subdirectory("${CMAKE_SOURCE_DIR}/src/app-nes/product" app-nes-product)
if(REPOSITORY_PRODUCTS_ONLY)
    return()
endif()
# Assertion expressions drive the Release test fixtures on every compiler.
if(MSVC)
    set(MYNES_TEST_ASSERTIONS /UNDEBUG)
else()
    set(MYNES_TEST_ASSERTIONS -UNDEBUG)
endif()
add_subdirectory("${CMAKE_SOURCE_DIR}/test/app-nes/core" test-app-nes-core)
add_subdirectory("${CMAKE_SOURCE_DIR}/test/app-nes/machine" test-app-nes-machine)
add_subdirectory("${CMAKE_SOURCE_DIR}/test/app-nes/product" test-app-nes-product)
add_subdirectory("${CMAKE_SOURCE_DIR}/test/app-nes/integration" test-app-nes-integration)
add_subdirectory("${CMAKE_SOURCE_DIR}/test/app-nes/diagnostic" test-app-nes-diagnostic)

# Imported MyNES test CMake owns direct CTest registration. Keep a
# product-local execution route without registering a second copy of those
# cases.
add_custom_target(app-nes-test-unit-binaries)
foreach(mynes_test_directory IN ITEMS
    "${CMAKE_SOURCE_DIR}/test/app-nes/core"
    "${CMAKE_SOURCE_DIR}/test/app-nes/machine"
    "${CMAKE_SOURCE_DIR}/test/app-nes/product")
    get_property(mynes_test_targets DIRECTORY "${mynes_test_directory}"
        PROPERTY BUILDSYSTEM_TARGETS)
    add_dependencies(app-nes-test-unit-binaries ${mynes_test_targets})
endforeach()

add_custom_target(app-nes-test-integration-binaries)
get_property(mynes_integration_test_targets DIRECTORY
    "${CMAKE_SOURCE_DIR}/test/app-nes/integration" PROPERTY BUILDSYSTEM_TARGETS)
add_dependencies(app-nes-test-integration-binaries ${mynes_integration_test_targets})

add_custom_target(app-nes-test-diagnostic-binaries DEPENDS
    app-nes-test-diagnostic-performance-probe app-nes-test-diagnostic-controller-input-probe app-nes-test-diagnostic-owner-rom-probe)

add_custom_target(app-nes-test-binaries)
add_dependencies(app-nes-test-binaries
    app-nes-test-unit-binaries
    app-nes-test-integration-binaries)

add_custom_target(app-nes-test-run-unit
    COMMAND "${CMAKE_CTEST_COMMAND}" --test-dir "${CMAKE_BINARY_DIR}/.inventory/mynes"
        --output-on-failure --no-tests=error -L "^unit$" -R "^mynes\\.(core|machine|app)\\."
    DEPENDS app-nes-test-unit-binaries
    COMMENT "Executing MyNES unit tests"
    VERBATIM)

add_custom_target(app-nes-test-run-integration
    COMMAND "${CMAKE_CTEST_COMMAND}" --test-dir "${CMAKE_BINARY_DIR}/.inventory/mynes"
        --output-on-failure --no-tests=error -L "^integration$" -R "^mynes\\.integration\\."
    DEPENDS app-nes-test-integration-binaries
    COMMENT "Executing MyNES integration tests"
    VERBATIM)

add_custom_target(app-nes-test-run
    COMMAND "${CMAKE_CTEST_COMMAND}" --test-dir "${CMAKE_BINARY_DIR}/.inventory/mynes"
        --output-on-failure --no-tests=error -R "^mynes\\."
    DEPENDS app-nes-test-binaries
    COMMENT "Executing MyNES product tests"
    VERBATIM)
