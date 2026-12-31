cmake_minimum_required(VERSION 3.23)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    if(LIB_TEST_LINK_PROBE)
        project(shared-test-ibmpc-product LANGUAGES NONE)
    else()
        project(shared-test-ibmpc-product LANGUAGES C)
    endif()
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

add_test(NAME ibmpc-product.test-boundaries COMMAND "${CMAKE_COMMAND}"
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

add_test(NAME ibmpc-product.corpus COMMAND "${CMAKE_COMMAND}"
    "-DCORPUS_ROOT=${CORPUS_ROOT}" -P "${CORPUS_ROOT}/verify_corpus.cmake")
set_tests_properties(ibmpc-product.corpus PROPERTIES LABELS "unit;ibmpc-product" TIMEOUT 30)
add_test(NAME ibmpc-product.corpus-negative COMMAND "${CMAKE_COMMAND}"
    "-DCORPUS_ROOT=${CORPUS_ROOT}" "-DPROBE_ROOT=${CMAKE_CURRENT_BINARY_DIR}/corpus-negative"
    -P "${CMAKE_CURRENT_LIST_DIR}/verify_negative.cmake")
add_test(NAME ibmpc-product.forbidden-link COMMAND "${CMAKE_COMMAND}"
    "-DROOT=${CMAKE_CURRENT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/links"
    "-DEXPECTED=Forbidden ibmpc-product edge: ibmpc-product -> lib/base"
    -P "${CMAKE_CURRENT_LIST_DIR}/../lib/support/verify_forbidden_link.cmake")
set_tests_properties(ibmpc-product.corpus-negative ibmpc-product.forbidden-link PROPERTIES LABELS "unit;ibmpc-product" TIMEOUT 30)
add_test(NAME ibmpc-product.test-manifest COMMAND "${CMAKE_COMMAND}"
    "-DTEST_ROOT=${CMAKE_CURRENT_SOURCE_DIR}"
    -P "${CMAKE_CURRENT_LIST_DIR}/../lib/support/verify_manifest.cmake")
set_tests_properties(ibmpc-product.test-manifest PROPERTIES LABELS "unit;ibmpc-product" TIMEOUT 30)
add_test(NAME ibmpc-product.test-types-boundary COMMAND "${CMAKE_COMMAND}"
    "-DTEST_ROOTS=${CMAKE_CURRENT_SOURCE_DIR}"
    -P "${CMAKE_CURRENT_LIST_DIR}/../lib/support/verify_types_boundary.cmake")
set_tests_properties(ibmpc-product.test-types-boundary PROPERTIES LABELS "unit;ibmpc-product" TIMEOUT 30)
add_test(NAME ibmpc-product.manifest COMMAND "${CMAKE_COMMAND}"
    "-DCORPUS_ROOT=${CORPUS_ROOT}"
    -P "${CORPUS_ROOT}/verify_manifest.cmake")
set_tests_properties(ibmpc-product.manifest PROPERTIES LABELS "unit;ibmpc-product" TIMEOUT 30)
include("${CMAKE_CURRENT_LIST_DIR}/../lib/support/verify_links.cmake")
set(providers ${library_components})
foreach(package IN ITEMS kvm emulator x86-debug)
    include("${shared_sources}/${package}/component_dependencies.cmake")
    foreach(component IN LISTS components)
        list(APPEND providers "${package}-${component}")
    endforeach()
endforeach()
include("${CORPUS_ROOT}/component_dependencies.cmake")

function(ibmpc_product_test_check_unit_links target)
    set(leaves emulator-product-monitor ${providers} ibmpc-product ibmpc-product-entry
        ibmpc-product-command ibmpc-product-hotkey ibmpc-product-floppy)
    lib_test_unit_links(ibmpc-product "${target}" "${components}" "" "${leaves}")
    foreach(real IN LISTS unit_links)
        if(real IN_LIST library_components)
            set(provider "lib/${real}")
        elseif(real STREQUAL "emulator-product-monitor")
            set(provider emulator/product)
        elseif(real IN_LIST providers)
            string(REGEX REPLACE "^(x86-debug|emulator|kvm)-" "\\1/" provider "${real}")
        else()
            continue()
        endif()
        foreach(owner IN LISTS unit_owners)
            ibmpc_product_check_edge("${owner}" "${provider}")
        endforeach()
    endforeach()
endfunction()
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
