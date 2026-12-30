add_executable(dll-raidenii-test-integration-selected-set-startup-probe selected_set_startup_probe.c)
target_link_libraries(dll-raidenii-test-integration-selected-set-startup-probe PRIVATE dll-raidenii-machine)

# Owner-ROM execution is opt-in.  It is not a unit or default CTest case.
add_custom_target(dll-raidenii-test-integration-selected-set-startup-probe-build
    DEPENDS dll-raidenii-test-integration-selected-set-startup-probe)

add_executable(dll-raidenii-test-integration-selected-set-product-console
    selected_set_product_console_smoke.c
    $<TARGET_OBJECTS:pc-fixture-console>)
target_include_directories(dll-raidenii-test-integration-selected-set-product-console PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}/../../..")
target_link_libraries(dll-raidenii-test-integration-selected-set-product-console PRIVATE lib-types lib-base)

add_custom_target(dll-raidenii-test-integration-selected-set-product-console-build
    DEPENDS dll-raidenii-test-integration-selected-set-product-console)
