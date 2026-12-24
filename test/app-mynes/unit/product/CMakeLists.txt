add_compile_options(${MYNES_TEST_ASSERTIONS})

add_executable(app-mynes-test-product-config config_smoke.c)
target_link_libraries(app-mynes-test-product-config PRIVATE app-mynes-product)
add_test(NAME mynes.app.config-smoke COMMAND app-mynes-test-product-config)

add_executable(app-mynes-test-product-command command_smoke.c)
target_link_libraries(app-mynes-test-product-command PRIVATE app-mynes-product)
add_test(NAME mynes.app.command-smoke COMMAND app-mynes-test-product-command)

add_executable(app-mynes-test-product-composition composition_smoke.c)
target_link_libraries(app-mynes-test-product-composition PRIVATE app-mynes-product-composition)
add_test(NAME mynes.app.composition-smoke COMMAND app-mynes-test-product-composition)

add_executable(app-mynes-test-product-battery-failure battery_failure_smoke.c)
target_link_libraries(app-mynes-test-product-battery-failure PRIVATE app-mynes-product-composition)
add_test(NAME mynes.app.battery-failure-smoke COMMAND app-mynes-test-product-battery-failure)

get_property(MYNES_PRODUCT_UNIT_TESTS DIRECTORY PROPERTY TESTS)
set_tests_properties(${MYNES_PRODUCT_UNIT_TESTS} PROPERTIES LABELS "unit;app-mynes")
