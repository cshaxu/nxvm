if(NOT DEFINED CORPUS_ROOT OR NOT DEFINED PROBE_ROOT)
    message(FATAL_ERROR "CORPUS_ROOT and PROBE_ROOT are required")
endif()
function(expect_rejected suffix appended)
    set(probe "${PROBE_ROOT}/${suffix}")
    file(REMOVE_RECURSE "${probe}")
    file(COPY "${CORPUS_ROOT}/" DESTINATION "${probe}")
    file(APPEND "${probe}/CMakeLists.txt" "\n${appended}\n")
    execute_process(COMMAND "${CMAKE_COMMAND}" "-DCORPUS_ROOT=${probe}"
        -P "${CORPUS_ROOT}/verify_corpus.cmake" RESULT_VARIABLE result
        OUTPUT_QUIET ERROR_VARIABLE error)
    if(result EQUAL 0 OR NOT error MATCHES "Forbidden ibmpc-product edge")
        message(FATAL_ERROR "ibmpc-product dependency gate accepted ${suffix}: ${error}")
    endif()
endfunction()
expect_rejected("floppy-debug" "target_link_libraries(ibmpc-product-floppy PRIVATE x86-debug-product)")
expect_rejected("implicit-floppy" "target_link_libraries(ibmpc-product-entry PUBLIC ibmpc-product-floppy)")
expect_rejected("session" "target_link_libraries(ibmpc-product INTERFACE kvm-session)")
expect_rejected("base" "target_link_libraries(ibmpc-product INTERFACE base)")
expect_rejected("command" "target_link_libraries(ibmpc-product-command PRIVATE ibmpc-product-hotkey)")
expect_rejected("hotkey" "target_link_libraries(ibmpc-product-hotkey PRIVATE ibmpc-product-command)")
expect_rejected("monitor" "target_link_libraries(ibmpc-product-hotkey PRIVATE emulator-product)")
expect_rejected("debug" "target_link_libraries(ibmpc-product-hotkey PRIVATE x86-debug-product)")
include("${CMAKE_CURRENT_LIST_DIR}/../lib/support/verify_diagnostic.cmake")
set(verifier "${CORPUS_ROOT}/verify_corpus.cmake")
function(reject expected)
    set(CORPUS_ROOT "${probe}")
    shared_verify("${expected}" include "${verifier}")
endfunction()
foreach(path IN ITEMS product/probe.c product/nested/probe.c)
    set(probe "${PROBE_ROOT}/layout")
    file(MAKE_DIRECTORY "${probe}/product/nested")
    file(WRITE "${probe}/CMakeLists.txt" "")
    file(WRITE "${probe}/${path}" "/* Unowned source must not be skipped. */\n")
    reject("Noncanonical ibmpc-product source")
    file(REMOVE "${probe}/${path}")
endforeach()

# Included and nested build descriptions obey the same package boundaries.
set(probe "${PROBE_ROOT}/build-bypass")
file(REMOVE_RECURSE "${probe}")
file(MAKE_DIRECTORY "${probe}/nested")
configure_file("${CORPUS_ROOT}/CMakeLists.txt" "${probe}/CMakeLists.txt" COPYONLY)
foreach(build_file IN ITEMS nested/CMakeLists.txt nested/links.cmake)
    file(APPEND "${probe}/CMakeLists.txt" "\ninclude(${build_file})\n")
    foreach(statement IN ITEMS
            "TaRgEt_LiNk_LiBrArIeS(ibmpc-product PRIVATE base)"
            "LINK_LIBRARIES(base)"
            "set_property(TARGET ibmpc-product APPEND PROPERTY LINK_LIBRARIES\n base)"
            "set_target_properties(ibmpc-product PROPERTIES INTERFACE_LINK_LIBRARIES\n base)")
        file(WRITE "${probe}/${build_file}" "${statement}\n")
        reject("Forbidden ibmpc-product edge|Use explicit ibmpc-product target_link_libraries")
    endforeach()
    file(REMOVE "${probe}/${build_file}")
endforeach()
set(probe "${PROBE_ROOT}/vocabulary")
file(MAKE_DIRECTORY "${probe}")
function(reject_source source expected)
    file(WRITE "${probe}/probe.c" "${source}\n")
    reject("${expected}")
endfunction()
reject_source("provider.handle_hotkey = dispatch;" "Only PC Entry")
reject_source("provider->handle_hotkey\n = dispatch;" "Only PC Entry")
reject_source("void *pointer = NULL;" "Raw CRT vocabulary")
reject_source("#include \"kvm/session/other_interface.h\"" "Forbidden ibmpc-product edge")
reject_source("#include SELECTED_HEADER" "Computed include")
string(CONCAT raw "int" "64_t")
reject_source("size_t count;" "Raw scalar size_t")
reject_source("unsigned flag = MEM_COMMIT;" "Platform implementation")
reject_source("HANDLE event;" "Platform implementation")
reject_source("void f(void) { fclose(0); }" "function/macro bypasses Types")
reject_source("${raw} value;" "Raw scalar ${raw}")
reject_source("#include \"lib/types/private.h\"" "Private dependency")

# Keep the injected queue oracle and independently link the real Machine.
set(probe "${PROBE_ROOT}/hotkey-only")
file(MAKE_DIRECTORY "${probe}/ibmpc-product")
foreach(path IN ITEMS CMakeLists.txt hotkey.c hotkey_interface.h)
    configure_file("${CORPUS_ROOT}/${path}" "${probe}/ibmpc-product/${path}" COPYONLY)
endforeach()
file(COPY "${CORPUS_ROOT}/../lib" DESTINATION "${probe}")
file(COPY "${CORPUS_ROOT}/../kvm/types" DESTINATION "${probe}/kvm")
file(COPY "${CORPUS_ROOT}/../emulator/machine" DESTINATION "${probe}/emulator")
file(COPY "${CORPUS_ROOT}/../emulator/session/result_interface.h" DESTINATION "${probe}/emulator/session")
file(WRITE "${probe}/actual.c" [=[
#include "ibmpc-product/hotkey_interface.h"
#if __has_include("x86-debug/product/debug_interface.h") || __has_include("ibmpc-product/entry_interface.h")
#error "Hotkey can see the excluded product"
#endif
int main(void)
{
    emulator_session_command_result result;
    return !ibmpc_product_hotkey_handle(LIB_NULL, EMULATOR_SESSION_MACHINE_PAUSED,
        (const lib_u8 *)"send-alt-tab", &result);
}
]=])
file(WRITE "${probe}/CMakeLists.txt" [=[
cmake_minimum_required(VERSION 3.23)
project(hotkey-only C)
set(CMAKE_C_STANDARD 11)
enable_testing()
add_subdirectory(lib EXCLUDE_FROM_ALL)
add_library(kvm-types INTERFACE)
target_link_libraries(kvm-types INTERFACE types)
add_subdirectory(emulator/machine)
set(IBMPC_PRODUCT_BUILD_COMMAND OFF)
add_subdirectory(ibmpc-product)
add_executable(chords "${driver}")
add_executable(actual actual.c)
foreach(target IN ITEMS chords actual)
    target_link_libraries(${target} PRIVATE ibmpc-product-hotkey)
    add_test(NAME ${target} COMMAND ${target})
endforeach()
get_target_property(links ibmpc-product-hotkey INTERFACE_LINK_LIBRARIES)
if(TARGET ibmpc-product-command OR TARGET ibmpc-product-entry OR TARGET x86-debug-product OR
        NOT links STREQUAL "emulator-machine;types")
    message(FATAL_ERROR "Hotkey must configure independently")
endif()
]=])
execute_process(COMMAND "${CMAKE_COMMAND}" -G Ninja -S "${probe}"
    -B "${probe}/build" "-DCMAKE_C_COMPILER=${compiler}"
    "-Ddriver=${CMAKE_CURRENT_LIST_DIR}/hotkey_smoke.c" COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND "${CMAKE_COMMAND}" --build "${probe}/build" --target chords actual --parallel 2
    COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND "${CMAKE_CTEST_COMMAND}" --test-dir "${probe}/build"
    --output-on-failure --no-tests=error COMMAND_ERROR_IS_FATAL ANY)

set(probe "${PROBE_ROOT}/policy")
file(MAKE_DIRECTORY "${probe}")
foreach(pair IN ITEMS "floppy.c entry_interface.h" "command.c floppy_interface.h"
        "hotkey.c entry_interface.h" "hotkey_interface.h command_interface.h"
        "hotkey_policy.c command_interface.h" "extensions_interface.h entry_interface.h"
        "ui_interface.h command_interface.h" "command.c entry_interface.h" "command_interface.h hotkey_interface.h")
    string(REPLACE " " ";" fields "${pair}")
    list(GET fields 0 source)
    list(GET fields 1 header)
    file(WRITE "${probe}/${source}" "#include \"ibmpc-product/${header}\"\n")
    reject("Forbidden PC policy include")
    file(REMOVE "${probe}/${source}")
endforeach()
file(WRITE "${probe}/hotkey.c" "#include \"x86-debug/product/debug_interface.h\"\n")
reject("Forbidden PC policy include")
file(REMOVE "${probe}/hotkey.c")

# Exercise the real registration hook in a disposable standalone configure.
file(WRITE "${PROBE_ROOT}/links.cmake" [=[
function(probe_links)
    include("${CMAKE_CURRENT_SOURCE_DIR}/../lib/support/verify_diagnostic.cmake")
    set(target ibmpc-product-test-command)
    add_library(helper INTERFACE)
    add_library(alias::session ALIAS kvm-session)
    target_link_libraries(${target} PRIVATE helper)
    target_link_libraries(helper INTERFACE types)
    shared_verify("" shared_verify_test_registration ibmpc-product)
    target_link_libraries(helper INTERFACE alias::session)
    shared_verify("ibmpc-product -> kvm/session" shared_verify_test_registration ibmpc-product)
    set_property(TARGET helper PROPERTY INTERFACE_LINK_LIBRARIES "")
    target_link_libraries(${target} PRIVATE base)
    shared_verify("ibmpc-product -> lib/base" shared_verify_test_registration ibmpc-product)
endfunction()
cmake_language(DEFER CALL probe_links)
]=])
execute_process(COMMAND "${CMAKE_COMMAND}" -G Ninja -S "${CMAKE_CURRENT_LIST_DIR}"
    -B "${PROBE_ROOT}/links" "-DCMAKE_C_COMPILER=${compiler}"
    "-DCMAKE_PROJECT_INCLUDE=${PROBE_ROOT}/links.cmake" COMMAND_ERROR_IS_FATAL ANY)
message(STATUS "ibmpc-product dependency negative coverage: OK")
