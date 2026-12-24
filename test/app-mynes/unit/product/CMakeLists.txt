add_compile_options(${MYNES_TEST_ASSERTIONS})

add_executable(mynes-app-config-smoke config_smoke.c)
target_link_libraries(mynes-app-config-smoke PRIVATE app-mynes-product)
add_test(NAME mynes.app.config-smoke COMMAND mynes-app-config-smoke)

add_executable(mynes-app-command-smoke command_smoke.c)
target_link_libraries(mynes-app-command-smoke PRIVATE app-mynes-product)
add_test(NAME mynes.app.command-smoke COMMAND mynes-app-command-smoke)

add_executable(mynes-app-composition-smoke composition_smoke.c)
target_link_libraries(mynes-app-composition-smoke PRIVATE app-mynes-product-composition)
add_test(NAME mynes.app.composition-smoke COMMAND mynes-app-composition-smoke)

add_executable(mynes-app-battery-failure-smoke battery_failure_smoke.c)
target_link_libraries(mynes-app-battery-failure-smoke PRIVATE app-mynes-product-composition)
add_test(NAME mynes.app.battery-failure-smoke COMMAND mynes-app-battery-failure-smoke)

get_property(MYNES_PRODUCT_UNIT_TESTS DIRECTORY PROPERTY TESTS)
set_tests_properties(${MYNES_PRODUCT_UNIT_TESTS} PROPERTIES LABELS "unit;app-mynes")
