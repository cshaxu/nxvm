# Explicit benchmark only: timing variance is not an ordinary CTest assertion.
add_executable(mynes-performance-probe performance_probe.c)
target_link_libraries(mynes-performance-probe PRIVATE mynes-rom-fixture lib-base lib-storage)
mynes_enable_strict_warnings(mynes-performance-probe)

if(WIN32)
    add_executable(mynes-performance-process EXCLUDE_FROM_ALL performance_process.c)
    target_link_libraries(mynes-performance-process PRIVATE lib-types)
    mynes_enable_strict_warnings(mynes-performance-process)
    if(MINGW)
        target_link_options(mynes-performance-process PRIVATE -municode)
    endif()
    add_dependencies(mynes-performance-probe mynes-performance-process)
endif()

# Bounded owner-ROM observations, not an automatic CTest assertion.
add_executable(mynes-controller-input-probe EXCLUDE_FROM_ALL controller_input_probe.c)
target_link_libraries(mynes-controller-input-probe PRIVATE mynes-rom-fixture kvm-base)
mynes_enable_strict_warnings(mynes-controller-input-probe)

add_executable(mynes-machine-owner-rom-probe EXCLUDE_FROM_ALL owner_rom_probe.c)
target_link_libraries(mynes-machine-owner-rom-probe PRIVATE mynes-rom-fixture)
target_compile_options(mynes-machine-owner-rom-probe PRIVATE ${MYNES_TEST_ASSERTIONS})
mynes_enable_strict_warnings(mynes-machine-owner-rom-probe)
