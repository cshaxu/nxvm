add_compile_options(${MYNES_TEST_ASSERTIONS})

add_executable(app-nes-test-product-config config_smoke.c)
target_link_libraries(app-nes-test-product-config PRIVATE app-nes-product)
add_test(NAME mynes.app.config-smoke COMMAND app-nes-test-product-config)

add_executable(app-nes-test-product-command command_smoke.c)
target_link_libraries(app-nes-test-product-command PRIVATE app-nes-product)
add_test(NAME mynes.app.command-smoke COMMAND app-nes-test-product-command)

add_executable(app-nes-test-product-composition composition_smoke.c)
target_link_libraries(app-nes-test-product-composition PRIVATE app-nes-product-composition)
add_test(NAME mynes.app.composition-smoke COMMAND app-nes-test-product-composition)

add_executable(app-nes-test-product-battery-failure battery_failure_smoke.c)
target_link_libraries(app-nes-test-product-battery-failure PRIVATE app-nes-product-composition)
add_test(NAME mynes.app.battery-failure-smoke COMMAND app-nes-test-product-battery-failure)

get_property(unit_targets DIRECTORY PROPERTY BUILDSYSTEM_TARGETS)
foreach(target IN LISTS unit_targets)
    lib_test_disk_policy(${target})
endforeach()
get_property(MYNES_PRODUCT_UNIT_TESTS DIRECTORY PROPERTY TESTS)
set_tests_properties(${MYNES_PRODUCT_UNIT_TESTS} PROPERTIES LABELS "unit;app-nes")
