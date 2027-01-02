include_guard(GLOBAL)
add_library(emulator-test-machine-input-probe OBJECT "${CMAKE_CURRENT_LIST_DIR}/input_probe.c")
target_link_libraries(emulator-test-machine-input-probe PRIVATE emulator-machine)
lib_test_assertions(emulator-test-machine-input-probe)
