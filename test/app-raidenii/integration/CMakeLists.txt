add_executable(app-raidenii-test-integration-selected-set-startup-probe selected_set_startup_probe.c)
target_link_libraries(app-raidenii-test-integration-selected-set-startup-probe PRIVATE app-raidenii-machine)

# Owner-ROM execution is opt-in.  It is not a unit or default CTest case.
add_custom_target(app-raidenii-test-integration-selected-set-startup-probe-build
    DEPENDS app-raidenii-test-integration-selected-set-startup-probe)

if(NOT WIN32)
    return()
endif()

include("${CMAKE_CURRENT_LIST_DIR}/../../setup/console.cmake")
add_executable(app-raidenii-test-integration-selected-set-product-console
    selected_set_product_console_smoke.c
    $<TARGET_OBJECTS:pc-fixture-console>)
target_include_directories(app-raidenii-test-integration-selected-set-product-console PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}/../../..")
target_link_libraries(app-raidenii-test-integration-selected-set-product-console PRIVATE lib-types lib-base)

add_custom_target(app-raidenii-test-integration-selected-set-product-console-build
    DEPENDS app-raidenii-test-integration-selected-set-product-console)
