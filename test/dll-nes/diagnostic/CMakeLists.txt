# Explicit benchmark only: timing variance is not an ordinary CTest assertion.
add_executable(dll-nes-test-diagnostic-performance-probe performance_probe.c)
target_link_libraries(dll-nes-test-diagnostic-performance-probe PRIVATE dll-nes-test-machine-rom-fixture lib-base lib-storage)
dll_nes_enable_strict_warnings(dll-nes-test-diagnostic-performance-probe)

if(WIN32)
    add_executable(dll-nes-test-diagnostic-performance-process EXCLUDE_FROM_ALL performance_process.c)
    target_link_libraries(dll-nes-test-diagnostic-performance-process PRIVATE lib-types)
    dll_nes_enable_strict_warnings(dll-nes-test-diagnostic-performance-process)
    if(MINGW)
        target_link_options(dll-nes-test-diagnostic-performance-process PRIVATE -municode)
    endif()
    add_dependencies(dll-nes-test-diagnostic-performance-probe dll-nes-test-diagnostic-performance-process)
endif()

# Bounded owner-ROM observations, not an automatic CTest assertion.
add_executable(dll-nes-test-diagnostic-controller-input-probe EXCLUDE_FROM_ALL controller_input_probe.c)
target_link_libraries(dll-nes-test-diagnostic-controller-input-probe PRIVATE dll-nes-test-machine-rom-fixture kvm-base)
dll_nes_enable_strict_warnings(dll-nes-test-diagnostic-controller-input-probe)

add_executable(dll-nes-test-diagnostic-owner-rom-probe EXCLUDE_FROM_ALL owner_rom_probe.c)
target_link_libraries(dll-nes-test-diagnostic-owner-rom-probe PRIVATE dll-nes-test-machine-rom-fixture)
target_compile_options(dll-nes-test-diagnostic-owner-rom-probe PRIVATE ${MYNES_TEST_ASSERTIONS})
dll_nes_enable_strict_warnings(dll-nes-test-diagnostic-owner-rom-probe)
