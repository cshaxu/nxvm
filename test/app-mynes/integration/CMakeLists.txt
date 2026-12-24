add_compile_options(${MYNES_TEST_ASSERTIONS})

add_executable(mynes-lifecycle-smoke lifecycle_smoke.c)
target_link_libraries(mynes-lifecycle-smoke PRIVATE app-mynes-machine-driver emulator-machine kvm-base lib-storage lib-base)

add_test(NAME mynes.integration.lifecycle-smoke COMMAND mynes-lifecycle-smoke)

add_executable(mynes-snapshot-transaction-smoke snapshot_transaction_smoke.c)
target_link_libraries(mynes-snapshot-transaction-smoke PRIVATE app-mynes-machine-driver emulator-machine kvm-base lib-storage lib-base)

add_test(NAME mynes.integration.snapshot-transaction-smoke COMMAND mynes-snapshot-transaction-smoke)

add_executable(mynes-app-snapshot-commands-smoke app_snapshot_commands_smoke.c)
target_link_libraries(mynes-app-snapshot-commands-smoke PRIVATE app-mynes-product app-mynes-machine-driver emulator-machine kvm-base lib-storage lib-base)
add_test(NAME mynes.integration.app-snapshot-commands-smoke COMMAND mynes-app-snapshot-commands-smoke)

add_executable(mynes-debug-workflow-smoke debug_workflow_smoke.c)
target_link_libraries(mynes-debug-workflow-smoke PRIVATE app-mynes-machine-driver emulator-machine kvm-base lib-storage lib-base)
add_test(NAME mynes.integration.debug-workflow-smoke COMMAND mynes-debug-workflow-smoke)

add_executable(mynes-app-debug-commands-smoke app_debug_commands_smoke.c)
target_link_libraries(mynes-app-debug-commands-smoke PRIVATE app-mynes-product app-mynes-machine-driver kvm-base lib-storage lib-base)
add_test(NAME mynes.integration.app-debug-commands-smoke COMMAND mynes-app-debug-commands-smoke)

add_executable(mynes-app-media-commands-smoke app_media_commands_smoke.c)
target_link_libraries(mynes-app-media-commands-smoke PRIVATE app-mynes-product app-mynes-machine-driver kvm-base lib-storage lib-base)
add_test(NAME mynes.integration.app-media-commands-smoke COMMAND mynes-app-media-commands-smoke)

add_executable(mynes-controller-rom-smoke controller_rom_smoke.c)
target_link_libraries(mynes-controller-rom-smoke PRIVATE mynes-rom-fixture lib-storage lib-base)
add_test(NAME mynes.integration.controller-rom-smoke COMMAND mynes-controller-rom-smoke)

add_executable(mynes-visual-rom-smoke visual_rom_smoke.c)
target_link_libraries(mynes-visual-rom-smoke PRIVATE mynes-rom-fixture lib-storage lib-base)
add_test(NAME mynes.integration.visual-rom-smoke COMMAND mynes-visual-rom-smoke)

add_executable(mynes-motion-rom-smoke motion_rom_smoke.c)
target_link_libraries(mynes-motion-rom-smoke PRIVATE mynes-rom-fixture lib-storage lib-base)
add_test(NAME mynes.integration.motion-rom-smoke COMMAND mynes-motion-rom-smoke)

add_executable(mynes-ppu-timing-rom-smoke ppu_timing_rom_smoke.c)
target_link_libraries(mynes-ppu-timing-rom-smoke PRIVATE mynes-rom-fixture lib-storage lib-base)
add_test(NAME mynes.integration.ppu-timing-rom-smoke COMMAND mynes-ppu-timing-rom-smoke)

if(WIN32)
    add_executable(mynes-native-window-smoke native_window_smoke.c)
    target_link_libraries(mynes-native-window-smoke PRIVATE app-mynes-product app-mynes-machine-driver
        emulator-machine emulator-session lib-storage lib-base)
    add_test(NAME mynes.integration.native-window-smoke COMMAND mynes-native-window-smoke)
    # This test creates a native Window and samples its composed client pixels.
    # It is a desktop integration check, not a headless automatic unit gate.

    add_executable(mynes-native-console-smoke native_console_smoke.c)
    target_link_libraries(mynes-native-console-smoke PRIVATE app-mynes-product app-mynes-machine-driver
        emulator-machine emulator-session lib-storage lib-base)
    add_test(NAME mynes.integration.native-console-smoke COMMAND mynes-native-console-smoke)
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
set_tests_properties(${MYNES_INTEGRATION_TESTS} PROPERTIES LABELS "integration;app-mynes")
if(WIN32)
    set_property(TEST
        mynes.integration.native-window-smoke
        mynes.integration.native-console-smoke
        APPEND PROPERTY LABELS desktop)
endif()
