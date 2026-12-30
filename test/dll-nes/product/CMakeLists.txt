add_compile_options(${MYNES_TEST_ASSERTIONS})

add_executable(dll-nes-test-product-config config_smoke.c)
target_link_libraries(dll-nes-test-product-config PRIVATE dll-nes-product)
add_test(NAME mynes.app.config-smoke COMMAND dll-nes-test-product-config)

add_executable(dll-nes-test-product-command command_smoke.c)
target_link_libraries(dll-nes-test-product-command PRIVATE dll-nes-product)
add_test(NAME mynes.app.command-smoke COMMAND dll-nes-test-product-command)

add_executable(dll-nes-test-product-composition composition_smoke.c)
target_link_libraries(dll-nes-test-product-composition PRIVATE dll-nes-product-composition)
add_test(NAME mynes.app.composition-smoke COMMAND dll-nes-test-product-composition)

add_executable(dll-nes-test-product-battery-failure battery_failure_smoke.c)
target_link_libraries(dll-nes-test-product-battery-failure PRIVATE dll-nes-product-composition)
add_test(NAME mynes.app.battery-failure-smoke COMMAND dll-nes-test-product-battery-failure)

get_property(MYNES_PRODUCT_UNIT_TESTS DIRECTORY PROPERTY TESTS)
set_tests_properties(${MYNES_PRODUCT_UNIT_TESTS} PROPERTIES LABELS "unit;dll-nes")
