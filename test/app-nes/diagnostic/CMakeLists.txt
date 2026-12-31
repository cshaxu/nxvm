# Explicit benchmark only: timing variance is not an ordinary CTest assertion.
add_executable(app-nes-test-diagnostic-performance-probe performance_probe.c)
target_link_libraries(app-nes-test-diagnostic-performance-probe PRIVATE app-nes-test-machine-rom-fixture lib-base lib-storage)
app_nes_enable_strict_warnings(app-nes-test-diagnostic-performance-probe)

if(WIN32)
    add_executable(app-nes-test-diagnostic-performance-process EXCLUDE_FROM_ALL performance_process.c)
    target_link_libraries(app-nes-test-diagnostic-performance-process PRIVATE lib-types)
    app_nes_enable_strict_warnings(app-nes-test-diagnostic-performance-process)
    if(MINGW)
        target_link_options(app-nes-test-diagnostic-performance-process PRIVATE -municode)
    endif()
    add_dependencies(app-nes-test-diagnostic-performance-probe app-nes-test-diagnostic-performance-process)
endif()

# Bounded owner-ROM observations, not an automatic CTest assertion.
add_executable(app-nes-test-diagnostic-controller-input-probe EXCLUDE_FROM_ALL controller_input_probe.c)
target_link_libraries(app-nes-test-diagnostic-controller-input-probe PRIVATE app-nes-test-machine-rom-fixture kvm-base)
app_nes_enable_strict_warnings(app-nes-test-diagnostic-controller-input-probe)

add_executable(app-nes-test-diagnostic-owner-rom-probe EXCLUDE_FROM_ALL owner_rom_probe.c)
target_link_libraries(app-nes-test-diagnostic-owner-rom-probe PRIVATE app-nes-test-machine-rom-fixture)
target_compile_options(app-nes-test-diagnostic-owner-rom-probe PRIVATE ${MYNES_TEST_ASSERTIONS})
app_nes_enable_strict_warnings(app-nes-test-diagnostic-owner-rom-probe)
