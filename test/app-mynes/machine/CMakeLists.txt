add_compile_options(${MYNES_TEST_ASSERTIONS})

function(app_mynes_test_add_machine_smoke name source)
    string(REPLACE ".c" "" test_name "${source}")
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE app-mynes-machine-driver)
    add_test(NAME mynes.machine.${test_name} COMMAND ${name})
endfunction()

app_mynes_test_add_machine_smoke(app-mynes-test-machine-pacing pacing_smoke.c)
app_mynes_test_add_machine_smoke(app-mynes-test-machine-battery-persistence battery_persistence_smoke.c)
target_link_libraries(app-mynes-test-machine-battery-persistence PRIVATE app-mynes-test-core-machine-fixture)
app_mynes_test_add_machine_smoke(app-mynes-test-machine-media-title-suffix media_title_suffix_smoke.c)
app_mynes_test_add_machine_smoke(app-mynes-test-machine-media-failure-contract media_failure_contract_smoke.c)
target_link_libraries(app-mynes-test-machine-media-failure-contract PRIVATE app-mynes-test-core-machine-fixture)
app_mynes_test_add_machine_smoke(app-mynes-test-machine-palette palette_smoke.c)
target_link_libraries(app-mynes-test-machine-palette PRIVATE app-mynes-test-core-machine-fixture)

get_property(MYNES_MACHINE_UNIT_TESTS DIRECTORY PROPERTY TESTS)
set(work "${REPOSITORY_TEST_WORK}/mynes/machine")
file(MAKE_DIRECTORY "${work}")
set_tests_properties(${MYNES_MACHINE_UNIT_TESTS} PROPERTIES LABELS "unit;app-mynes"
    WORKING_DIRECTORY "${work}")

add_library(app-mynes-test-machine-rom-fixture STATIC rom_fixture.c)
target_link_libraries(app-mynes-test-machine-rom-fixture PUBLIC app-mynes-machine-driver app-mynes-test-core-machine-fixture)
app_mynes_enable_strict_warnings(app-mynes-test-machine-rom-fixture)
