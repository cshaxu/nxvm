add_compile_options(${MYNES_TEST_ASSERTIONS})

add_executable(dll-nes-test-integration-lifecycle lifecycle_smoke.c)
target_link_libraries(dll-nes-test-integration-lifecycle PRIVATE dll-nes-machine-driver emulator-machine kvm-base lib-storage lib-base)

add_test(NAME mynes.integration.lifecycle-smoke COMMAND dll-nes-test-integration-lifecycle)

add_executable(dll-nes-test-integration-snapshot-transaction snapshot_transaction_smoke.c)
target_link_libraries(dll-nes-test-integration-snapshot-transaction PRIVATE dll-nes-machine-driver emulator-machine kvm-base lib-storage lib-base)

add_test(NAME mynes.integration.snapshot-transaction-smoke COMMAND dll-nes-test-integration-snapshot-transaction)

add_executable(dll-nes-test-integration-app-snapshot-commands app_snapshot_commands_smoke.c)
target_link_libraries(dll-nes-test-integration-app-snapshot-commands PRIVATE dll-nes-product dll-nes-machine-driver emulator-machine kvm-base lib-storage lib-base)
add_test(NAME mynes.integration.app-snapshot-commands-smoke COMMAND dll-nes-test-integration-app-snapshot-commands)

add_executable(dll-nes-test-integration-debug-workflow debug_workflow_smoke.c)
target_link_libraries(dll-nes-test-integration-debug-workflow PRIVATE dll-nes-machine-driver emulator-machine kvm-base lib-storage lib-base)
add_test(NAME mynes.integration.debug-workflow-smoke COMMAND dll-nes-test-integration-debug-workflow)

add_executable(dll-nes-test-integration-app-debug-commands app_debug_commands_smoke.c)
target_link_libraries(dll-nes-test-integration-app-debug-commands PRIVATE dll-nes-product dll-nes-machine-driver kvm-base lib-storage lib-base)
add_test(NAME mynes.integration.app-debug-commands-smoke COMMAND dll-nes-test-integration-app-debug-commands)

add_executable(dll-nes-test-integration-app-media-commands app_media_commands_smoke.c)
target_link_libraries(dll-nes-test-integration-app-media-commands PRIVATE dll-nes-product dll-nes-machine-driver kvm-base lib-storage lib-base)
add_test(NAME mynes.integration.app-media-commands-smoke COMMAND dll-nes-test-integration-app-media-commands)

add_executable(dll-nes-test-integration-controller-rom controller_rom_smoke.c)
target_link_libraries(dll-nes-test-integration-controller-rom PRIVATE dll-nes-test-machine-rom-fixture lib-storage lib-base)
add_test(NAME mynes.integration.controller-rom-smoke COMMAND dll-nes-test-integration-controller-rom)

add_executable(dll-nes-test-integration-visual-rom visual_rom_smoke.c)
target_link_libraries(dll-nes-test-integration-visual-rom PRIVATE dll-nes-test-machine-rom-fixture lib-storage lib-base)
add_test(NAME mynes.integration.visual-rom-smoke COMMAND dll-nes-test-integration-visual-rom)

add_executable(dll-nes-test-integration-motion-rom motion_rom_smoke.c)
target_link_libraries(dll-nes-test-integration-motion-rom PRIVATE dll-nes-test-machine-rom-fixture lib-storage lib-base)
add_test(NAME mynes.integration.motion-rom-smoke COMMAND dll-nes-test-integration-motion-rom)

add_executable(dll-nes-test-integration-ppu-timing-rom ppu_timing_rom_smoke.c)
target_link_libraries(dll-nes-test-integration-ppu-timing-rom PRIVATE dll-nes-test-machine-rom-fixture lib-storage lib-base)
add_test(NAME mynes.integration.ppu-timing-rom-smoke COMMAND dll-nes-test-integration-ppu-timing-rom)

if(WIN32)
    add_executable(dll-nes-test-integration-native-window native_window_smoke.c
        ../../../src/exe-nxvm/product.c)
    target_link_libraries(dll-nes-test-integration-native-window PRIVATE dll-nes-product dll-nes-machine-driver
        emulator-product emulator-machine emulator-session lib-storage lib-base)
    add_test(NAME mynes.integration.native-window-smoke COMMAND dll-nes-test-integration-native-window)
    # This test creates a native Window and samples its composed client pixels.
    # It is a desktop integration check, not a headless automatic unit gate.

    add_executable(dll-nes-test-integration-native-console native_console_smoke.c
        ../../../src/exe-nxvm/product.c)
    target_link_libraries(dll-nes-test-integration-native-console PRIVATE dll-nes-product dll-nes-machine-driver
        emulator-product emulator-machine emulator-session lib-storage lib-base)
    add_test(NAME mynes.integration.native-console-smoke COMMAND dll-nes-test-integration-native-console)
    # It drives and samples a native Console; keep it with the other
    # desktop-composition checks rather than the headless automatic suite.
    # Both desktop probes manipulate process-visible Window/Console state.
    # Serialize them so their result proves their own composition contract,
    # rather than host foreground or Console arbitration.
    set_tests_properties(
        mynes.integration.native-window-smoke
        mynes.integration.native-console-smoke
        PROPERTIES RUN_SERIAL TRUE)
endif()

get_property(MYNES_INTEGRATION_TESTS DIRECTORY PROPERTY TESTS)
set(work "${REPOSITORY_TEST_WORK}/mynes/integration")
file(MAKE_DIRECTORY "${work}")
set_tests_properties(${MYNES_INTEGRATION_TESTS} PROPERTIES LABELS "integration;dll-nes"
    WORKING_DIRECTORY "${work}")
if(WIN32)
    set_property(TEST
        mynes.integration.native-window-smoke
        mynes.integration.native-console-smoke
        APPEND PROPERTY LABELS desktop)
endif()

if(TARGET pc-fixture-console)
    add_executable(dll-nes-test-integration-product-console EXCLUDE_FROM_ALL
        product_console_smoke.c $<TARGET_OBJECTS:pc-fixture-console>)
    target_include_directories(dll-nes-test-integration-product-console PRIVATE "${CMAKE_SOURCE_DIR}")
    target_link_libraries(dll-nes-test-integration-product-console PRIVATE lib-types lib-base)
    dll_nes_enable_strict_warnings(dll-nes-test-integration-product-console)
endif()
