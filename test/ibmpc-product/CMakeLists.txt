cmake_minimum_required(VERSION 3.23)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(shared-test-ibmpc-product LANGUAGES C)
    enable_testing()
endif()
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()
get_filename_component(CORPUS_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../src/ibmpc-product" ABSOLUTE)
if(NOT TARGET ibmpc-product)
    add_subdirectory("${CORPUS_ROOT}" "${CMAKE_CURRENT_BINARY_DIR}/ibmpc-product")
endif()
include("${CMAKE_CURRENT_LIST_DIR}/../lib/support/register.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../src/ibmpc-product/name_policy.cmake")
if(NOT DEFINED LIB_CHECK_OPTIONS)
    lib_test_policies("${ibmpc-product_test_layers}")
endif()

foreach(leaf IN ITEMS hotkey command floppy entry)
    get_target_property(actual ibmpc-product-${leaf} SOURCES)
    set(expected "${leaf}.c")
    if(leaf STREQUAL "hotkey")
        list(APPEND expected hotkey_policy.c)
    endif()
    if(NOT actual STREQUAL expected)
        message(FATAL_ERROR "Unexpected PC source ownership: ${leaf} -> ${actual}")
    endif()
endforeach()

add_test(NAME ibmpc-product.test-boundaries COMMAND "${CMAKE_COMMAND}" ${LIB_CHECK_OPTIONS}
    "-DTEST_ROOT=${CMAKE_CURRENT_SOURCE_DIR}" "-DTEST_LAYER=ibmpc-product"
    "-DTEST_SOURCE_ROOT=${CORPUS_ROOT}"
    -P "${CMAKE_CURRENT_LIST_DIR}/../lib/support/verify_test_boundaries.cmake")
set_tests_properties(ibmpc-product.test-boundaries PROPERTIES LABELS "unit;ibmpc-product" TIMEOUT 30)
set(SHARED_IBMPC_PRODUCT_TEST_TARGETS)

lib_test_register(ibmpc-product floppy ibmpc-product-floppy)
lib_test_register(ibmpc-product hotkey ibmpc-product-hotkey)
lib_test_register(ibmpc-product hotkey_policy ibmpc-product-hotkey)
if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
    foreach(target IN ITEMS ibmpc-product-test-hotkey ibmpc-product-test-hotkey-policy)
        target_link_options(${target} PRIVATE "-Wl,-Map=${CMAKE_CURRENT_BINARY_DIR}/${target}.map")
    endforeach()
endif()
lib_test_register(ibmpc-product debug_result ibmpc-product-command)
lib_test_register(ibmpc-product entry ibmpc-product-entry)
lib_test_register(ibmpc-product entry_policy ibmpc-product-entry)
lib_test_register(ibmpc-product command ibmpc-product-command)

add_test(NAME ibmpc-product.corpus COMMAND "${CMAKE_COMMAND}" ${LIB_CHECK_OPTIONS}
    "-DCORPUS_ROOT=${CORPUS_ROOT}" -P "${CORPUS_ROOT}/verify_corpus.cmake")
set_tests_properties(ibmpc-product.corpus PROPERTIES LABELS "unit;ibmpc-product" TIMEOUT 30)
add_test(NAME ibmpc-product.test-manifest COMMAND "${CMAKE_COMMAND}"
    "-DTEST_ROOT=${CMAKE_CURRENT_SOURCE_DIR}"
    -P "${CMAKE_CURRENT_LIST_DIR}/../lib/support/verify_manifest.cmake")
set_tests_properties(ibmpc-product.test-manifest PROPERTIES LABELS "unit;ibmpc-product" TIMEOUT 30)
add_test(NAME ibmpc-product.manifest COMMAND "${CMAKE_COMMAND}"
    "-DCORPUS_ROOT=${CORPUS_ROOT}"
    -P "${CORPUS_ROOT}/verify_manifest.cmake")
set_tests_properties(ibmpc-product.manifest PROPERTIES LABELS "unit;ibmpc-product" TIMEOUT 30)
include("${CMAKE_CURRENT_LIST_DIR}/verify_links.cmake")
lib_test_verify_registration(ibmpc-product)

# Compile each public header independently and track transitive changes with Ninja.
if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
    file(GLOB headers "${CORPUS_ROOT}/*_interface.h")
    foreach(header IN LISTS headers)
        get_filename_component(name "${header}" NAME)
        add_custom_command(OUTPUT "${name}.deps"
            COMMAND "${CMAKE_C_COMPILER}" -std=c11 "-I${CORPUS_ROOT}/.." -x c -fsyntax-only
                -MD -MT "${name}.deps" -MF "${name}.deps" "${header}"
            DEPENDS "${header}" DEPFILE "${name}.deps" VERBATIM)
        list(APPEND closures "${name}.deps")
    endforeach()
    set(verify "${CMAKE_CURRENT_LIST_DIR}/verify_closure.cmake")
    add_custom_command(OUTPUT closure.checked
        COMMAND "${CMAKE_COMMAND}" "-DHEADERS=${closures}" -P "${verify}"
        COMMAND "${CMAKE_COMMAND}" -E touch closure.checked
        DEPENDS "${verify}" ${closures} ibmpc-product-test-hotkey ibmpc-product-test-hotkey-policy VERBATIM)
    list(APPEND SHARED_IBMPC_PRODUCT_TEST_TARGETS closure.checked)
endif()
add_custom_target(shared-ibmpc-product-tests ALL DEPENDS ${SHARED_IBMPC_PRODUCT_TEST_TARGETS})
