cmake_minimum_required(VERSION 3.23)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(shared-test-x86-debug LANGUAGES C)
    enable_testing()
endif()
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()
get_filename_component(CORPUS_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../src/x86-debug" ABSOLUTE)
if(NOT TARGET x86-debug-product)
    add_subdirectory("${CORPUS_ROOT}" "${CMAKE_CURRENT_BINARY_DIR}/x86-debug")
endif()
include("${CMAKE_CURRENT_LIST_DIR}/../lib/support/register.cmake")

add_test(NAME x86-debug.test-boundaries COMMAND "${CMAKE_COMMAND}"
    "-DTEST_ROOT=${CMAKE_CURRENT_SOURCE_DIR}" "-DTEST_LAYER=x86-debug"
    "-DTEST_SOURCE_ROOT=${CORPUS_ROOT}"
    -P "${CMAKE_CURRENT_LIST_DIR}/../lib/support/verify_test_boundaries.cmake")
set_tests_properties(x86-debug.test-boundaries PROPERTIES LABELS "unit;x86-debug" TIMEOUT 30)
set(SHARED_X86_DEBUG_TEST_TARGETS)

function(x86_debug_test_fixture target register)
    get_property(before TARGET "${target}" PROPERTY SOURCES)
    cmake_language(CALL "${register}" "${target}")
    get_property(added TARGET "${target}" PROPERTY SOURCES)
    list(REMOVE_ITEM added ${before})
    set(fixtures "")
    foreach(file IN LISTS added)
        cmake_path(NORMAL_PATH file)
        cmake_path(RELATIVE_PATH file)
        list(APPEND fixtures "${file}")
    endforeach()
    set(fixture_${target} "${fixtures}" PARENT_SCOPE)
endfunction()

lib_test_register(x86-debug product/access x86-debug-product-linear)
lib_test_register(x86-debug product/output x86-debug-product)
lib_test_register(x86-debug product/linear x86-debug-product)
if(lib_test_desktop)
    lib_test_register(x86-debug product/machine x86-debug-product lib-base)
    x86_debug_test_fixture(x86-debug-test-product-machine lib_storage_test_file_probe)
endif()
lib_test_register(x86-debug xasm32/xasm32 x86-debug-xasm32)
lib_test_register(x86-debug xasm32/xasm32_contract x86-debug-xasm32)
lib_test_register(x86-debug xasm32/xasm32_bounds x86-debug-xasm32)
x86_debug_test_fixture(x86-debug-test-xasm32-xasm32-bounds lib_types_test_guard)
add_test(NAME x86-debug.corpus COMMAND "${CMAKE_COMMAND}"
    "-DCORPUS_ROOT=${CORPUS_ROOT}" -P "${CORPUS_ROOT}/verify_corpus.cmake")
set_tests_properties(x86-debug.corpus PROPERTIES LABELS "unit;x86-debug" TIMEOUT 30)
add_test(NAME x86-debug.corpus-negative COMMAND "${CMAKE_COMMAND}"
    "-DCORPUS_ROOT=${CORPUS_ROOT}" "-DPROBE_ROOT=${CMAKE_CURRENT_BINARY_DIR}/corpus-negative"
    -P "${CMAKE_CURRENT_LIST_DIR}/verify_negative.cmake")
add_test(NAME x86-debug.consumer-link COMMAND "${CMAKE_COMMAND}"
    "-DCORPUS_ROOT=${CORPUS_ROOT}" "-DPROBE_ROOT=${CMAKE_CURRENT_BINARY_DIR}/consumer-link"
    "-DCMAKE_C_COMPILER_LAUNCHER=${CMAKE_C_COMPILER_LAUNCHER}"
    "-Dcompiler=${CMAKE_C_COMPILER}" -P "${CMAKE_CURRENT_LIST_DIR}/verify_consumer.cmake")
set_tests_properties(x86-debug.corpus-negative x86-debug.consumer-link PROPERTIES COST 12 LABELS "unit;x86-debug" TIMEOUT 30)
add_test(NAME x86-debug.test-manifest COMMAND "${CMAKE_COMMAND}"
    "-DTEST_ROOT=${CMAKE_CURRENT_SOURCE_DIR}"
    -P "${CMAKE_CURRENT_LIST_DIR}/../lib/support/verify_manifest.cmake")
set_tests_properties(x86-debug.test-manifest PROPERTIES LABELS "unit;x86-debug" TIMEOUT 30)
add_test(NAME x86-debug.test-types-boundary COMMAND "${CMAKE_COMMAND}"
    "-DTEST_ROOTS=${CMAKE_CURRENT_SOURCE_DIR}"
    -P "${CMAKE_CURRENT_LIST_DIR}/../lib/support/verify_types_boundary.cmake")
set_tests_properties(x86-debug.test-types-boundary PROPERTIES LABELS "unit;x86-debug" TIMEOUT 30)
add_test(NAME x86-debug.manifest COMMAND "${CMAKE_COMMAND}"
    "-DCORPUS_ROOT=${CORPUS_ROOT}"
    -P "${CORPUS_ROOT}/verify_manifest.cmake")
set_tests_properties(x86-debug.manifest PROPERTIES LABELS "unit;x86-debug" TIMEOUT 30)
include("${CMAKE_CURRENT_LIST_DIR}/../lib/support/verify_links.cmake")
include("${shared_sources}/kvm/component_dependencies.cmake")
list(TRANSFORM components PREPEND "kvm-" OUTPUT_VARIABLE kvm_providers)
include("${shared_sources}/emulator/component_dependencies.cmake")
list(TRANSFORM components PREPEND "emulator-" OUTPUT_VARIABLE emulator_providers)
include("${CORPUS_ROOT}/component_dependencies.cmake")

function(x86_debug_test_check_unit_links target)
    set(leaves ${library_components} ${kvm_providers} ${emulator_providers} x86-debug-xasm32 x86-debug-product x86-debug-product-linear)
    lib_test_unit_links(x86-debug "${target}" "${components}" "x86-debug-" "${leaves}")
    foreach(real IN LISTS unit_links)
        if(real IN_LIST library_components)
            set(provider "lib/${real}")
        elseif(real STREQUAL "x86-debug-product-linear")
            set(provider x86-debug/product)
        elseif(real IN_LIST leaves)
            string(REGEX REPLACE "^(x86-debug|emulator|kvm)-" "\\1/" provider "${real}")
        else()
            continue()
        endif()
        foreach(owner IN LISTS unit_owners)
            if(target STREQUAL "x86-debug-test-product-machine" AND owner STREQUAL "product" AND real STREQUAL "base")
                continue()
            endif()
            x86_debug_check_edge("${owner}" "${provider}")
        endforeach()
    endforeach()
endfunction()
lib_test_verify_registration(x86-debug)

add_custom_target(shared-x86-debug-tests DEPENDS ${SHARED_X86_DEBUG_TEST_TARGETS})
