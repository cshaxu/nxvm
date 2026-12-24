add_executable(app-myraidenii-test-integration-selected-set-startup-probe selected_set_startup_probe.c)
target_link_libraries(app-myraidenii-test-integration-selected-set-startup-probe PRIVATE app-myraidenii-machine)

# Owner-ROM execution is opt-in.  It is not a unit or default CTest case.
add_custom_target(app-myraidenii-test-integration-selected-set-startup-probe-build
    DEPENDS app-myraidenii-test-integration-selected-set-startup-probe)

add_executable(app-myraidenii-test-integration-selected-set-product-console
    selected_set_product_console_smoke.c
    $<TARGET_OBJECTS:pc-fixture-console>)
target_include_directories(app-myraidenii-test-integration-selected-set-product-console PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}/../../..")
target_link_libraries(app-myraidenii-test-integration-selected-set-product-console PRIVATE lib-types lib-base)

add_custom_target(app-myraidenii-test-integration-selected-set-product-console-build
    DEPENDS app-myraidenii-test-integration-selected-set-product-console)
