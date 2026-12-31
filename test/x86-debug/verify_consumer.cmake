cmake_minimum_required(VERSION 3.23)
if(NOT PROBE_ROOT OR NOT compiler)
    message(FATAL_ERROR "Explicit consumer directory and compiler required")
endif()
file(MAKE_DIRECTORY "${PROBE_ROOT}")
find_program(CMAKE_MAKE_PROGRAM ninja REQUIRED)

set(probe "${PROBE_ROOT}/assembler-project")
include("${CMAKE_CURRENT_LIST_DIR}/../lib/support/consumer.cmake")
lib_test_consumer_inputs(x86-debug/CMakeLists.txt x86-debug/xasm32 lib/types
    x86-debug/product/linear.c x86-debug/product/linear_interface.h x86-debug/product/protocol_interface.h)
lib_test_consumer_file("${probe}" CMakeLists.txt [=[
cmake_minimum_required(VERSION 3.23)
project(xasm32-only C)
set(CMAKE_C_STANDARD 11)
enable_testing()
set(X86_DEBUG_BUILD_PRODUCT OFF)
add_subdirectory("@shared_src@/x86-debug" x86-debug)
add_executable(linear "${access}")
target_link_libraries(linear PRIVATE x86-debug-product-linear)
add_test(NAME linear COMMAND linear)
add_executable(assembler "@CMAKE_CURRENT_LIST_DIR@/xasm32/xasm32_smoke.c")
target_link_libraries(assembler PRIVATE x86-debug-xasm32)
add_test(NAME assembler COMMAND assembler)
get_target_property(links x86-debug-xasm32 INTERFACE_LINK_LIBRARIES)
if(TARGET x86-debug-product OR TARGET emulator-machine OR links)
    message(FATAL_ERROR "xasm32 must configure independently")
endif()
]=])
lib_test_consumer_build("${probe}" "${compiler}"
    "${CMAKE_CURRENT_LIST_DIR}/product/access_smoke.c" "${CMAKE_CURRENT_LIST_DIR}/xasm32/xasm32_smoke.c")
if(configure_consumer)
    execute_process(COMMAND "${CMAKE_COMMAND}" -G Ninja -S "${probe}"
        "-DCMAKE_C_COMPILER_LAUNCHER=${CMAKE_C_COMPILER_LAUNCHER}"
        -B "${bin}" "-Daccess=${CMAKE_CURRENT_LIST_DIR}/product/access_smoke.c" "-DCMAKE_C_COMPILER=${compiler}" COMMAND_ERROR_IS_FATAL ANY)
endif()
execute_process(COMMAND "${CMAKE_COMMAND}" --build "${bin}" --parallel 1
    COMMAND_ERROR_IS_FATAL ANY)
# The two leaf targets share a configure step but cannot consume one another.
lib_test_consumer_dependencies("(xasm32|assembler)[.]dir/.*:.*/src/x86-debug/product/|linear[.]dir/.*:.*/src/x86-debug/xasm32/")
execute_process(COMMAND "${CMAKE_CTEST_COMMAND}" --test-dir "${bin}"
    --output-on-failure --no-tests=error COMMAND_ERROR_IS_FATAL ANY)

# Reconfigure the standalone registration hook on every invocation.
lib_test_consumer_file("${PROBE_ROOT}" links.cmake [=[
function(x86_debug_test_probe_links)
    include("${CMAKE_CURRENT_SOURCE_DIR}/../lib/support/verify_diagnostic.cmake")
    set(target x86-debug-test-xasm32-xasm32)
    add_library(x86-debug-test-helper INTERFACE)
    add_library(alias::product ALIAS x86-debug-product)
    target_link_libraries(${target} PRIVATE x86-debug-test-helper)
    lib_test_verify("" lib_test_verify_registration x86-debug)
    target_link_libraries(x86-debug-test-helper INTERFACE alias::product)
    lib_test_verify("xasm32 -> x86-debug/product" lib_test_verify_registration x86-debug)
    set_property(TARGET x86-debug-test-helper PROPERTY INTERFACE_LINK_LIBRARIES "")
    set(product x86-debug-test-product-output)
    add_library(x86-debug-test-product-helper INTERFACE)
    target_link_libraries(${product} PRIVATE x86-debug-test-product-helper)
    target_link_libraries(x86-debug-test-product-helper INTERFACE kvm-base)
    lib_test_verify("product -> kvm/base" lib_test_verify_registration x86-debug)
    set_property(TARGET x86-debug-test-product-helper PROPERTY INTERFACE_LINK_LIBRARIES "")
    get_property(original TARGET ${product} PROPERTY LINK_LIBRARIES)
    target_link_libraries(${product} PRIVATE lib-base)
    lib_test_verify("product -> lib/base" lib_test_verify_registration x86-debug)
    set_property(TARGET ${product} PROPERTY LINK_LIBRARIES "${original}")
    target_link_libraries(${target} PRIVATE emulator-machine)
    # Exercise real rejection before generating a malformed build graph.
    message(STATUS "Checking forbidden test edge")
    lib_test_verify_registration(x86-debug)
endfunction()
cmake_language(DEFER CALL x86_debug_test_probe_links)
]=])
execute_process(COMMAND "${CMAKE_COMMAND}" -G Ninja -S "${CMAKE_CURRENT_LIST_DIR}"
    -B "${PROBE_ROOT}/links" "-DCMAKE_C_COMPILER=${compiler}"
    "-DCMAKE_PROJECT_INCLUDE=${PROBE_ROOT}/links.cmake"
    RESULT_VARIABLE result OUTPUT_VARIABLE log ERROR_VARIABLE error)
if(result EQUAL 0 OR NOT log MATCHES "Checking forbidden test edge" OR
   NOT error MATCHES "Forbidden x86-debug edge: xasm32 -> emulator/machine")
    message(FATAL_ERROR "Expected configured edge rejection: ${error}")
endif()
