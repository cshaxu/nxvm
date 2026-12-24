if(CMAKE_SCRIPT_MODE_FILE)
    set(rom "runos: ROM signature 534F524E and HLT verified twice\n")
    set(create "cleanup: create failed\ncleanup: released\n")
    set(once "cleanup: released\ncleanup: retained\ncleanup: released\n")
    set(always "cleanup: released\ncleanup: retained\ncleanup: retained\n")
    set(soft "")
    execute_process(COMMAND "${PROGRAM}" "${OPTION}"
        RESULT_VARIABLE status OUTPUT_VARIABLE output ERROR_VARIABLE diagnostic)
    if(MARKER STREQUAL "soft" AND NOT diagnostic STREQUAL "runos: host service unsupported\n")
        message(FATAL_ERROR "Unexpected capability diagnostic: ${diagnostic}")
    endif()
    if(NOT status STREQUAL "${EXPECTED}" OR NOT output STREQUAL "${${MARKER}}")
        message(FATAL_ERROR "${MARKER}: expected exit ${EXPECTED}, got ${status}, stdout: ${output}")
    endif()
    return()
endif()

function(runos_check name target option expected marker)
    add_test(NAME runos.${name} COMMAND "${CMAKE_COMMAND}"
        "-DPROGRAM=$<TARGET_FILE:${target}>" "-DOPTION=${option}"
        "-DEXPECTED=${expected}" "-DMARKER=${marker}" -P "${CMAKE_CURRENT_LIST_FILE}")
    set_tests_properties(runos.${name} PROPERTIES LABELS "runos;integration" TIMEOUT 60)
endfunction()

add_test(NAME runos.governance
    COMMAND "${CMAKE_COMMAND}" -P "${PROJECT_SOURCE_DIR}/tools/runos/check.cmake")
set_tests_properties(runos.governance PROPERTIES LABELS "runos;governance" TIMEOUT 60)

if(TARGET app-runos)
    add_executable(runos-scanout-check machine/scanout.c $<TARGET_OBJECTS:app-runos-scanout-objects>)
    add_executable(runos-draw-check machine/draw.c $<TARGET_OBJECTS:app-runos-scanout-objects>)
    add_executable(runos-ddc-check firmware/ddc.c $<TARGET_OBJECTS:app-runos-vbe>
        addon/common/vbe.c ../../src/app-runos/addon/common/vbe.c)
    add_test(NAME runos.addon COMMAND runos-ddc-check addon)
    set_tests_properties(runos.addon PROPERTIES LABELS "runos;unit" TIMEOUT 60)
    target_link_libraries(runos-scanout-check PRIVATE emulator-machine kvm-base)
    target_link_libraries(runos-draw-check PRIVATE emulator-machine kvm-base)
    foreach(kind IN ITEMS scanout draw ddc)
        target_include_directories(runos-${kind}-check PRIVATE ../../src/app-runos)
        target_link_libraries(runos-${kind}-check PRIVATE x86-core-base)
        target_compile_options(runos-${kind}-check PRIVATE $<TARGET_PROPERTY:app-runos-product-objects,COMPILE_OPTIONS>
            "$<IF:$<C_COMPILER_ID:MSVC>,/UNDEBUG,-UNDEBUG>")
        add_test(NAME runos.${kind} COMMAND runos-${kind}-check)
        set_tests_properties(runos.${kind} PROPERTIES LABELS "runos;unit" TIMEOUT 60)
    endforeach()

    add_executable(runos-resources-check board/resources.c)
    target_include_directories(runos-resources-check PRIVATE ../../src/app-runos)
    target_link_libraries(runos-resources-check PRIVATE nxvm-hardware-board-at)
    target_compile_options(runos-resources-check PRIVATE $<TARGET_PROPERTY:app-runos-product-objects,COMPILE_OPTIONS>
        "$<IF:$<C_COMPILER_ID:MSVC>,/UNDEBUG,-UNDEBUG>")
    add_test(NAME runos.resources COMMAND runos-resources-check)
    set_tests_properties(runos.resources PROPERTIES LABELS "runos;unit" TIMEOUT 60)
    if(TARGET build-unit-tests)
        add_dependencies(build-unit-tests runos-resources-check runos-scanout-check runos-ddc-check runos-draw-check)
    endif()

    function(runos_integration name)
        set(target runos-${name}-check)
        add_executable(${target} integration/machine/${name}.c $<TARGET_OBJECTS:app-runos-probe-objects> ${ARGN})
        target_include_directories(${target} PRIVATE ../../src/app-runos)
        x86_core_select_machine(${target} x86-core-whp)
        target_link_libraries(${target} PRIVATE x86-core-machine-api lib-base)
        target_compile_options(${target} PRIVATE $<TARGET_PROPERTY:app-runos-product-objects,COMPILE_OPTIONS>
            "$<IF:$<C_COMPILER_ID:MSVC>,/UNDEBUG,-UNDEBUG>")
        add_test(NAME runos.${name} COMMAND ${target})
        set_tests_properties(runos.${name} PROPERTIES LABELS "runos;integration" TIMEOUT 60 RUN_SERIAL TRUE)
        if(TARGET build-integration-tests)
            add_dependencies(build-integration-tests ${target})
        endif()
    endfunction()
    runos_integration(service integration/machine/busy.c integration/machine/wake.c)
    set(display_objects $<TARGET_OBJECTS:app-runos-display-objects>)
    runos_integration(control storage/optical.c $<TARGET_OBJECTS:app-runos-control-objects> $<TARGET_OBJECTS:app-runos-power-objects>
        $<TARGET_OBJECTS:app-runos-scanout-objects> $<TARGET_OBJECTS:app-runos-bus-objects> ${display_objects})
    target_link_libraries(runos-control-check PRIVATE nxvm-hardware-chip-optical nxvm-hardware-chip-svga nxvm-hardware-chip-uart16550 nxvm-hardware-ata-dma emulator-machine kvm-base nxvm-hardware-board-base)
    target_link_libraries(runos-service-check PRIVATE nxvm-hardware-chip-svga nxvm-hardware-board-base nxvm-hardware-chip-uart16550)

    find_program(runos_nasm nasm REQUIRED)
    set(probe_dir "${CMAKE_CURRENT_SOURCE_DIR}/integration/firmware")
    set(bar_source "${CMAKE_CURRENT_SOURCE_DIR}/integration/machine/bar.asm")
    set(bar_payload "${CMAKE_CURRENT_BINARY_DIR}/bar_code.c")
    add_custom_command(OUTPUT "${bar_payload}"
        COMMAND "${runos_nasm}" -f bin "${bar_source}" -o bar.bin
        COMMAND "${CMAKE_COMMAND}" "-DROM=bar.bin" "-DPAYLOAD=${bar_payload}"
            -P "${probe_dir}/pack.cmake"
        DEPENDS "${bar_source}" "${probe_dir}/pack.cmake" VERBATIM)
    target_sources(runos-service-check PRIVATE integration/machine/power.c $<TARGET_OBJECTS:app-runos-power-objects>
        integration/machine/bar.c $<TARGET_OBJECTS:app-runos-bus-objects> ${display_objects} "${bar_payload}")
    add_test(NAME runos.bar COMMAND runos-service-check bar)
    set_tests_properties(runos.bar PROPERTIES LABELS "runos;integration" TIMEOUT 60 RUN_SERIAL TRUE)
    if(MINGW)
        target_link_options(runos-service-check PRIVATE LINKER:--wrap=WHvRunVirtualProcessor
            LINKER:--wrap=WHvUnmapGpaRange)
    endif()
    target_include_directories(runos-service-check PRIVATE integration/machine)
    set(header "${CMAKE_CURRENT_BINARY_DIR}/memory_rom.h")
    add_custom_command(OUTPUT "${header}"
        COMMAND "${runos_nasm}" -f bin "${probe_dir}/memory.asm" -o memory.rom
        COMMAND "${CMAKE_COMMAND}" "-DROM=memory.rom" "-DHEADER=${header}" -P "${probe_dir}/pack.cmake"
        DEPENDS "${probe_dir}/memory.asm" "${probe_dir}/pack.cmake" VERBATIM)
    add_executable(runos-memory-check integration/firmware/check.c integration/firmware/serial.c
        $<TARGET_OBJECTS:app-runos-memory-objects> $<TARGET_OBJECTS:app-runos-power-objects> "${header}" $<TARGET_OBJECTS:app-runos-firmware> $<TARGET_OBJECTS:app-runos-vbe>)
    add_dependencies(runos-memory-check app-runos-roms)
    set_target_properties(runos-memory-check PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/src/app-runos")
    target_include_directories(runos-memory-check PRIVATE ../../src/app-runos "${CMAKE_CURRENT_BINARY_DIR}")
    target_compile_options(runos-memory-check PRIVATE $<TARGET_PROPERTY:app-runos-product-objects,COMPILE_OPTIONS>
        "$<IF:$<C_COMPILER_ID:MSVC>,/UNDEBUG,-UNDEBUG>")
    x86_core_select_machine(runos-memory-check x86-core-whp)
    target_link_libraries(runos-memory-check PRIVATE x86-core-machine-api nxvm-hardware-board-base
        nxvm-hardware-chip-uart16550 bcrypt)
    add_test(NAME runos.memory COMMAND runos-memory-check)
    add_test(NAME runos.acpi COMMAND runos-memory-check acpi)
    set_tests_properties(runos.memory runos.acpi PROPERTIES LABELS "runos;integration" TIMEOUT 60 RUN_SERIAL TRUE)

    add_executable(runos-monitor-check integration/product/monitor.c ../../src/app-runos/board/boot.c
        ${runos_all_objects})
    target_include_directories(runos-monitor-check PRIVATE ../../src/app-runos)
    target_compile_options(runos-monitor-check PRIVATE "$<TARGET_PROPERTY:app-runos-product-objects,COMPILE_OPTIONS>")
    x86_core_select_machine(runos-monitor-check x86-core-whp)
    target_link_libraries(runos-monitor-check PRIVATE nxvm-hardware-chip-optical nxvm-hardware-chip-svga nxvm-hardware-ata-dma nxvm-hardware-chip-uart16550 lib-storage x86-core-machine-api emulator-product ibmpc-product-hotkey
        nxvm-hardware-board-base nxvm-hardware-adapter)
    add_executable(runos-soft-check ${runos_all_objects} $<TARGET_OBJECTS:app-runos-firmware> $<TARGET_OBJECTS:app-runos-vbe>)
    x86_core_select_machine(runos-soft-check x86-core-machine)
    target_link_libraries(runos-soft-check PRIVATE nxvm-hardware-chip-optical nxvm-hardware-chip-svga nxvm-hardware-ata-dma nxvm-hardware-chip-uart16550 lib-storage bcrypt x86-core-machine-api emulator-product ibmpc-product-hotkey nxvm-hardware-board-base nxvm-hardware-adapter)
    # Keep provider symbols inspectable when the native test aggregate is absent.
    if(repository_core_ipo)
        target_link_options(runos-soft-check PRIVATE "$<$<CONFIG:Release>:-fno-lto>")
    endif()
    shared_register_machine_link_check(x86-core-whp app-runos)
    shared_register_machine_link_check(x86-core-soft runos-soft-check)

    find_program(runos_node node REQUIRED)
    # Manual offline qualification requires owner media and Windows attach rights.
    add_executable(runos-native-check EXCLUDE_FROM_ALL integration/product/native.c)
    target_link_libraries(runos-native-check PRIVATE lib-types user32 gdi32 bcrypt)
    if(REPOSITORY_QUALIFICATION_DIR)
        foreach(kind IN ITEMS dos graphics qualify pci linear native sp2)
            add_test(NAME runos.guest-${kind}
                COMMAND "${runos_node}" "${CMAKE_CURRENT_SOURCE_DIR}/integration/product/windows.cjs"
                    "${kind}" "$<TARGET_FILE:app-runos>" "$<TARGET_FILE:runos-native-check>"
                    "${REPOSITORY_QUALIFICATION_DIR}/runos-${kind}")
            set_tests_properties(runos.guest-${kind} PROPERTIES
                LABELS "runos;integration;desktop" WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
                TIMEOUT 190 RUN_SERIAL TRUE)
        endforeach()
    endif()
    target_compile_options(runos-native-check PRIVATE $<TARGET_PROPERTY:app-runos-product-objects,COMPILE_OPTIONS>)
    if(MINGW)
        target_link_options(runos-native-check PRIVATE -municode)
    endif()

    add_executable(runos-mount-check EXCLUDE_FROM_ALL integration/storage/mount.c)
    target_link_libraries(runos-mount-check PRIVATE lib-types virtdisk uuid user32)
    target_compile_options(runos-mount-check PRIVATE $<TARGET_PROPERTY:app-runos-product-objects,COMPILE_OPTIONS>)
    if(MINGW)
        target_link_options(runos-mount-check PRIVATE -municode)
    endif()

    add_executable(runos-vhd-check storage/vhd.c $<TARGET_OBJECTS:app-runos-vhd-objects>)
    target_include_directories(runos-vhd-check PRIVATE ../../src/app-runos)
    target_link_libraries(runos-vhd-check PRIVATE lib-storage)
    target_compile_options(runos-vhd-check PRIVATE $<TARGET_PROPERTY:app-runos-product-objects,COMPILE_OPTIONS>
        "$<IF:$<C_COMPILER_ID:MSVC>,/UNDEBUG,-UNDEBUG>")
    if(TARGET build-unit-tests)
        add_dependencies(build-unit-tests runos-vhd-check)
    endif()
    add_test(NAME runos.vhd COMMAND "${runos_node}"
        "${CMAKE_CURRENT_LIST_DIR}/storage/fixed.cjs" "$<TARGET_FILE:runos-vhd-check>")
    set_tests_properties(runos.vhd PROPERTIES LABELS "runos;unit" TIMEOUT 60)
    add_test(NAME runos.lease COMMAND "${runos_node}"
        "${CMAKE_CURRENT_LIST_DIR}/integration/product/lease.cjs" "$<TARGET_FILE:app-runos>" "${runos_nasm}")
    set_tests_properties(runos.lease PROPERTIES LABELS "runos;integration" TIMEOUT 60 RUN_SERIAL TRUE)

    # Keep interrupted disk tests outside the Ninja cache.
    set(disk_work "${REPOSITORY_QUALIFICATION_DIR}")
    if(NOT disk_work)
        set(disk_work "${CMAKE_SOURCE_DIR}/build")
    endif()
    set_tests_properties(runos.vhd runos.lease PROPERTIES WORKING_DIRECTORY "${disk_work}")

    add_test(NAME runos.console COMMAND "${runos_node}"
        "${CMAKE_CURRENT_LIST_DIR}/integration/product/post.cjs" "$<TARGET_FILE:runos-monitor-check>" monitor)
    set_tests_properties(runos.console PROPERTIES LABELS "runos;integration" TIMEOUT 60 RUN_SERIAL TRUE)

    add_executable(runos-probe-check $<TARGET_OBJECTS:runos-probe-fixture> $<TARGET_OBJECTS:app-runos-probe-objects>)
    target_include_directories(runos-probe-check PRIVATE ../../src/app-runos)
    target_compile_options(runos-probe-check PRIVATE "$<TARGET_PROPERTY:app-runos-product-objects,COMPILE_OPTIONS>")
    x86_core_select_machine(runos-probe-check x86-core-whp)
    target_link_libraries(runos-probe-check PRIVATE x86-core-machine-api)
    test_fixture_object(runos-probe-fixture
        integration/product/probe.c runos-probe-check)
    add_test(NAME runos.post COMMAND "${runos_node}"
        "${CMAKE_CURRENT_LIST_DIR}/integration/product/post.cjs" "$<TARGET_FILE:app-runos>")
    set_tests_properties(runos.post PROPERTIES LABELS "runos;integration" TIMEOUT 60 RUN_SERIAL TRUE)
    add_test(NAME runos.machine COMMAND runos-probe-check --check-machine)
    set_tests_properties(runos.machine PROPERTIES LABELS "runos;integration" TIMEOUT 60)
    runos_check(soft runos-soft-check "" 2 soft)
    runos_check(rom runos-probe-check --check-rom 0 rom)

    if(MINGW AND CMAKE_C_COMPILER_ID STREQUAL "GNU")
        target_compile_definitions(runos-vhd-check PRIVATE RUNOS_STORAGE_FAULTS=1)
        target_link_options(runos-vhd-check PRIVATE
            LINKER:--wrap=fwrite LINKER:--wrap=fflush LINKER:--wrap=fclose)
        add_executable(runos-cleanup-check integration/machine/cleanup.c
            $<TARGET_OBJECTS:runos-probe-fixture> $<TARGET_OBJECTS:app-runos-probe-objects>)
        target_include_directories(runos-cleanup-check PRIVATE ../../src/app-runos)
        x86_core_select_machine(runos-cleanup-check x86-core-whp)
        target_link_libraries(runos-cleanup-check PRIVATE x86-core-machine-api)
        target_compile_options(runos-cleanup-check PRIVATE -Wall -Wextra -Wpedantic -Werror)
        target_link_options(runos-cleanup-check PRIVATE
            LINKER:--wrap=WHvCreateVirtualProcessor LINKER:--wrap=WHvDeletePartition)
        foreach(fault IN ITEMS create once always)
            runos_check(cleanup.${fault} runos-cleanup-check --check-rom 1 ${fault})
            set_tests_properties(runos.cleanup.${fault} PROPERTIES ENVIRONMENT "RUNOS_FAULT=${fault}")
        endforeach()
        if(TARGET build-integration-tests)
            add_dependencies(build-integration-tests runos-cleanup-check)
        endif()
    endif()

    if(TARGET build-unit-tests)
        # Keep root test-only link flags off the production binary.
        add_custom_target(runos-check-binaries DEPENDS app-runos runos-soft-check)
        add_dependencies(build-unit-tests runos-check-binaries)
        add_dependencies(build-integration-tests app-runos runos-soft-check runos-probe-check runos-monitor-check runos-memory-check)
    endif()
endif()
