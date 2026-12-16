add_executable(myraidenii-selected-set-startup-probe selected_set_startup_probe.c)
target_link_libraries(myraidenii-selected-set-startup-probe PRIVATE myraidenii-machine)

# Owner-ROM execution is opt-in.  It is not a unit or default CTest case.
add_custom_target(myraidenii-selected-set-startup-probe-build
    DEPENDS myraidenii-selected-set-startup-probe)

add_executable(myraidenii-selected-set-product-console-smoke
    selected_set_product_console_smoke.c
    "${CMAKE_CURRENT_LIST_DIR}/../../setup/console_process.c")
target_include_directories(myraidenii-selected-set-product-console-smoke PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}/../../..")
target_link_libraries(myraidenii-selected-set-product-console-smoke PRIVATE types base)

add_custom_target(myraidenii-selected-set-product-console-smoke-build
    DEPENDS myraidenii-selected-set-product-console-smoke)
