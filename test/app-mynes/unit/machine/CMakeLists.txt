add_compile_options(${MYNES_TEST_ASSERTIONS})

function(mynes_add_machine_smoke name source)
    string(REPLACE ".c" "" test_name "${source}")
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE app-mynes-machine-driver)
    add_test(NAME mynes.machine.${test_name} COMMAND ${name})
endfunction()

mynes_add_machine_smoke(mynes-machine-pacing-smoke pacing_smoke.c)
mynes_add_machine_smoke(mynes-machine-battery-persistence-smoke battery_persistence_smoke.c)
target_link_libraries(mynes-machine-battery-persistence-smoke PRIVATE mynes-core-machine-fixture)
mynes_add_machine_smoke(mynes-machine-media-title-suffix-smoke media_title_suffix_smoke.c)
mynes_add_machine_smoke(mynes-machine-media-failure-contract-smoke media_failure_contract_smoke.c)
target_link_libraries(mynes-machine-media-failure-contract-smoke PRIVATE mynes-core-machine-fixture)
mynes_add_machine_smoke(mynes-machine-palette-smoke palette_smoke.c)
target_link_libraries(mynes-machine-palette-smoke PRIVATE mynes-core-machine-fixture)

get_property(MYNES_MACHINE_UNIT_TESTS DIRECTORY PROPERTY TESTS)
set_tests_properties(${MYNES_MACHINE_UNIT_TESTS} PROPERTIES LABELS "unit;app-mynes")

add_library(mynes-rom-fixture STATIC rom_fixture.c)
target_link_libraries(mynes-rom-fixture PUBLIC app-mynes-machine-driver mynes-core-machine-fixture)
mynes_enable_strict_warnings(mynes-rom-fixture)
