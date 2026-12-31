cmake_minimum_required(VERSION 3.23)
if(NOT PROBE_ROOT OR NOT compiler)
    message(FATAL_ERROR "Explicit consumer directory and compiler required")
endif()
file(MAKE_DIRECTORY "${PROBE_ROOT}")
find_program(CMAKE_MAKE_PROGRAM ninja REQUIRED)

# Compile every public header as the first and only include.
file(GLOB headers "${CORPUS_ROOT}/*_interface.h")
foreach(header IN LISTS headers)
    execute_process(COMMAND "${compiler}" -std=c11 "-I${CORPUS_ROOT}/.." -x c -fsyntax-only
        -MMD -MF "${PROBE_ROOT}/header.d" "${header}" COMMAND_ERROR_IS_FATAL ANY)
    file(READ "${PROBE_ROOT}/header.d" deps)
    get_filename_component(name "${header}" NAME)
    if((name MATCHES "^(hotkey|floppy|extensions|command_extensions|ui)" AND deps MATCHES "x86-debug/|ibmpc-product/command_interface") OR
       (name MATCHES "^(command|floppy|ui)" AND deps MATCHES "ibmpc-product/hotkey") OR
       (name MATCHES "^hotkey" AND deps MATCHES "ibmpc-product/(command_extensions|extensions|entry|floppy)"))
        message(FATAL_ERROR "Unexpected PC header closure: ${deps}")
    endif()
endforeach()

# Build real providers with neither the PC composition sources nor Debug present.
set(probe "${PROBE_ROOT}/hotkey-only")
file(REMOVE_RECURSE "${probe}")
file(MAKE_DIRECTORY "${probe}/ibmpc-product")
foreach(path IN ITEMS CMakeLists.txt hotkey.c hotkey_interface.h hotkey_policy.c hotkey_policy_interface.h)
    configure_file("${CORPUS_ROOT}/${path}" "${probe}/ibmpc-product/${path}" COPYONLY)
endforeach()
foreach(package IN ITEMS lib kvm emulator)
    file(COPY "${CORPUS_ROOT}/../${package}" DESTINATION "${probe}")
endforeach()
file(WRITE "${probe}/actual.c" [=[
#include "ibmpc-product/hotkey_policy_interface.h"
#include "lib/types/text_interface.h"
#if __has_include("x86-debug/product/debug_interface.h") || __has_include("ibmpc-product/entry_interface.h")
#error "Hotkey can see the excluded product"
#endif
static lib_bool submit(void *context, emulator_machine *machine,
    emulator_session_machine_state state, const char *id, emulator_session_command_result *out_result)
{
    (void)machine;
    (void)out_result;
    return context && state == EMULATOR_SESSION_MACHINE_RUNNING && !lib_text_compare(id, "custom");
}
int main(void)
{
    emulator_session_command_result result;
    emulator_product_monitor_provider monitor = {0};
    ibmpc_product_hotkey extra = {{"Ctrl+Alt+W", "custom"},
        {'W', LIB_KEY_MODIFIER_CONTROL | LIB_KEY_MODIFIER_ALT, "custom", LIB_FALSE}};
    ibmpc_product_hotkey_context policy = {.extensions = {&extra, 1u, submit, &monitor}};
    if (!ibmpc_product_hotkey_handle(LIB_NULL, EMULATOR_SESSION_MACHINE_PAUSED,
            (const lib_u8 *)"send-alt-tab", &result)) return 1;
    if (ibmpc_product_hotkey_configure(&policy, &monitor) != LIB_STATUS_OK ||
        policy.registry.count != 7u || monitor.hotkeys.count != 7u ||
        monitor.hotkeys.rows != policy.help) return 2;
    for (lib_size i = 0; i < 7u; ++i)
        if (policy.registry.entries[i].key != (lib_key)"IFMPDTW"[i] ||
            monitor.hotkeys.rows[i].key[9] != "IFMPDTW"[i]) return 3;
    const lib_u8 *pause = policy.registry.entries[3].identifier;
    if (!ibmpc_product_hotkey_dispatch(&policy, &monitor, EMULATOR_SESSION_MACHINE_RUNNING,
            pause, &result) || result.request != EMULATOR_SESSION_REQUEST_PAUSE) return 4;
    if (!ibmpc_product_hotkey_dispatch(&policy, &monitor, EMULATOR_SESSION_MACHINE_PAUSED,
            pause, &result) || result.request != EMULATOR_SESSION_REQUEST_RESUME) return 5;
    if (!ibmpc_product_hotkey_dispatch(&policy, &monitor, EMULATOR_SESSION_MACHINE_RUNNING,
            policy.registry.entries[6].identifier, &result)) return 6;
    extra.registration.key = 'I';
    return ibmpc_product_hotkey_configure(&policy, &monitor) == LIB_STATUS_OK;
}
]=])
file(WRITE "${probe}/CMakeLists.txt" [=[
cmake_minimum_required(VERSION 3.23)
project(hotkey-only C)
set(CMAKE_C_STANDARD 11)
enable_testing()
set(IBMPC_PRODUCT_BUILD_COMMAND OFF)
add_subdirectory(ibmpc-product)
add_executable(chords "${driver}")
add_executable(actual actual.c)
foreach(target IN ITEMS chords actual)
    target_link_libraries(${target} PRIVATE ibmpc-product-hotkey)
    target_link_options(${target} PRIVATE "-Wl,-Map=${target}.map")
    add_test(NAME ${target} COMMAND ${target})
endforeach()
get_target_property(sources ibmpc-product-hotkey SOURCES)
if(TARGET ibmpc-product-command OR TARGET ibmpc-product-entry OR TARGET ibmpc-product OR
   TARGET ibmpc-product-floppy OR TARGET x86-debug-product OR NOT sources STREQUAL "hotkey.c;hotkey_policy.c")
    message(FATAL_ERROR "Hotkey must configure independently")
endif()
]=])
include("${CMAKE_CURRENT_LIST_DIR}/../lib/support/consumer.cmake")
lib_test_consumer_build("${probe}" "${compiler}" "${CMAKE_MAKE_PROGRAM}"
    "${CMAKE_CURRENT_LIST_DIR}/hotkey_smoke.c")
execute_process(COMMAND "${CMAKE_COMMAND}" -G Ninja -S "${probe}"
    "-DCMAKE_C_COMPILER_LAUNCHER=${CMAKE_C_COMPILER_LAUNCHER}"
    -B "${bin}" "-DCMAKE_C_COMPILER=${compiler}"
    "-Ddriver=${CMAKE_CURRENT_LIST_DIR}/hotkey_smoke.c" COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND "${CMAKE_COMMAND}" --build "${bin}" --target chords actual --parallel 2
    COMMAND_ERROR_IS_FATAL ANY)
# Check build dependencies as well as members extracted by the linker.
file(GLOB_RECURSE built RELATIVE "${bin}" "${bin}/*.obj" "${bin}/*.o")
foreach(object IN LISTS built)
    if(object MATCHES "/(emulator-(product|control|session)|kvm-(session|window|console)|lib-(window|console|console-broker))[.]dir/")
        message(FATAL_ERROR "Unrelated Hotkey build input: ${object}")
    endif()
endforeach()
foreach(target IN ITEMS actual chords)
    file(READ "${bin}/${target}.map" map)
    if(map MATCHES "x86-debug|ibmpc-product-(entry|command|floppy)|libemulator-(session|product[.])|libkvm-(console|window|session)" OR
       (target STREQUAL "chords" AND map MATCHES "ibmpc_product_hotkey_configure|emulator_product_monitor_request_lifecycle") OR
       (target STREQUAL "actual" AND NOT map MATCHES "ibmpc_product_hotkey_configure"))
        message(FATAL_ERROR "Unexpected Hotkey link closure: ${target}")
    endif()
endforeach()
execute_process(COMMAND "${CMAKE_CTEST_COMMAND}" --test-dir "${bin}"
    --output-on-failure --no-tests=error COMMAND_ERROR_IS_FATAL ANY)

# Reconfigure the standalone registration hook on every invocation.
file(WRITE "${PROBE_ROOT}/links.cmake" [=[
function(ibmpc_product_test_probe_links)
    include("${CMAKE_CURRENT_SOURCE_DIR}/../lib/support/verify_diagnostic.cmake")
    set(target ibmpc-product-test-command)
    add_library(ibmpc-product-test-helper INTERFACE)
    add_library(alias::session ALIAS kvm-session)
    target_link_libraries(${target} PRIVATE ibmpc-product-test-helper)
    target_link_libraries(ibmpc-product-test-helper INTERFACE lib-types)
    lib_test_verify("" lib_test_verify_registration ibmpc-product)
    target_link_libraries(ibmpc-product-test-helper INTERFACE alias::session)
    lib_test_verify("ibmpc-product -> kvm/session" lib_test_verify_registration ibmpc-product)
    set_property(TARGET ibmpc-product-test-helper PROPERTY INTERFACE_LINK_LIBRARIES "")
    target_link_libraries(${target} PRIVATE lib-base)
    lib_test_verify("ibmpc-product -> lib/base" lib_test_verify_registration ibmpc-product)
endfunction()
cmake_language(DEFER CALL ibmpc_product_test_probe_links)
]=])
execute_process(COMMAND "${CMAKE_COMMAND}" -G Ninja -S "${CMAKE_CURRENT_LIST_DIR}"
    -B "${PROBE_ROOT}/links" "-DCMAKE_C_COMPILER=${compiler}"
    "-DCMAKE_PROJECT_INCLUDE=${PROBE_ROOT}/links.cmake" COMMAND_ERROR_IS_FATAL ANY)
message(STATUS "ibmpc-product dependency negative coverage: OK")
