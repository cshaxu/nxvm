add_compile_options(${MYNES_TEST_ASSERTIONS})

function(dll_nes_test_add_machine_smoke name source)
    string(REPLACE ".c" "" test_name "${source}")
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE dll-nes-machine-driver)
    add_test(NAME mynes.machine.${test_name} COMMAND ${name})
endfunction()

dll_nes_test_add_machine_smoke(dll-nes-test-machine-pacing pacing_smoke.c)
dll_nes_test_add_machine_smoke(dll-nes-test-machine-battery-persistence battery_persistence_smoke.c)
target_link_libraries(dll-nes-test-machine-battery-persistence PRIVATE dll-nes-test-core-machine-fixture)
dll_nes_test_add_machine_smoke(dll-nes-test-machine-media-title-suffix media_title_suffix_smoke.c)
dll_nes_test_add_machine_smoke(dll-nes-test-machine-media-failure-contract media_failure_contract_smoke.c)
target_link_libraries(dll-nes-test-machine-media-failure-contract PRIVATE dll-nes-test-core-machine-fixture)
dll_nes_test_add_machine_smoke(dll-nes-test-machine-palette palette_smoke.c)
target_link_libraries(dll-nes-test-machine-palette PRIVATE dll-nes-test-core-machine-fixture)

get_property(MYNES_MACHINE_UNIT_TESTS DIRECTORY PROPERTY TESTS)
set(work "${REPOSITORY_TEST_WORK}/mynes/machine")
file(MAKE_DIRECTORY "${work}")
set_tests_properties(${MYNES_MACHINE_UNIT_TESTS} PROPERTIES LABELS "unit;dll-nes"
    WORKING_DIRECTORY "${work}")

add_library(dll-nes-test-machine-rom-fixture STATIC rom_fixture.c)
target_link_libraries(dll-nes-test-machine-rom-fixture PUBLIC dll-nes-machine-driver dll-nes-test-core-machine-fixture)
dll_nes_enable_strict_warnings(dll-nes-test-machine-rom-fixture)
