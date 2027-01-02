if(CMAKE_SCRIPT_MODE_FILE)
    set(rom "runos: ROM signature 534F524E and HLT verified twice\n")
    set(create "cleanup: create failed\ncleanup: released\n")
    set(once "cleanup: released\ncleanup: retained\ncleanup: released\n")
    set(always "cleanup: released\ncleanup: retained\ncleanup: retained\n")
    execute_process(COMMAND "${PROGRAM}" "${OPTION}"
        RESULT_VARIABLE status OUTPUT_VARIABLE output ERROR_VARIABLE diagnostic)
    if(NOT status STREQUAL "${EXPECTED}" OR NOT output STREQUAL "${${MARKER}}")
        message(FATAL_ERROR "${MARKER}: expected exit ${EXPECTED}, got ${status}, stdout: ${output}")
    endif()
    return()
endif()

function(app_runos_test_check name target option expected marker)
    add_test(NAME runos.${name} COMMAND "${CMAKE_COMMAND}"
        "-DPROGRAM=$<TARGET_FILE:${target}>" "-DOPTION=${option}"
        "-DEXPECTED=${expected}" "-DMARKER=${marker}" -P "${CMAKE_CURRENT_LIST_FILE}")
    set_tests_properties(runos.${name} PROPERTIES LABELS "runos;integration" TIMEOUT 60)
endfunction()

if(TARGET app-runos AND MINGW AND CMAKE_C_COMPILER_ID STREQUAL "GNU")
    set(runos_link_check "-DRUNOS_MAP=$<TARGET_FILE:app-runos>.map")
endif()
add_test(NAME runos.governance
    COMMAND "${CMAKE_COMMAND}" ${runos_link_check} -P "${PROJECT_SOURCE_DIR}/tools/runos/check.cmake")
set_tests_properties(runos.governance PROPERTIES LABELS "runos;gate" TIMEOUT 60)

if(TARGET app-runos)
    add_executable(app-runos-test-scanout-check machine/scanout.c machine/console.c machine/gpu.c
        $<TARGET_OBJECTS:app-runos-gpu-objects>
        $<TARGET_OBJECTS:app-runos-scanout-objects> $<TARGET_OBJECTS:app-runos-capture-objects>
        $<TARGET_OBJECTS:app-runos-display-objects> $<TARGET_OBJECTS:app-runos-bus-objects>)
    add_executable(app-runos-test-draw-check machine/draw.c $<TARGET_OBJECTS:app-runos-scanout-objects>)
    add_executable(app-runos-test-ddc-check firmware/ddc.c $<TARGET_OBJECTS:app-runos-vbe>
        addon/common/vbe.c ../../src/app-runos/addon/common/vbe.c)
    add_test(NAME runos.addon COMMAND app-runos-test-ddc-check addon)
    set_tests_properties(runos.addon PROPERTIES LABELS "runos;unit" TIMEOUT 60)
    target_link_libraries(app-runos-test-scanout-check PRIVATE d3d11 emulator-machine kvm-base
        ibmpc-hardware-chip-svga ibmpc-hardware-adapter ibmpc-hardware-board-base x86-core-machine-api)
    x86_core_select_machine(app-runos-test-scanout-check x86-core-whp)
    target_link_libraries(app-runos-test-draw-check PRIVATE emulator-machine kvm-base)
    add_test(NAME runos.gpu COMMAND app-runos-test-scanout-check gpu)
    set_tests_properties(runos.gpu PROPERTIES LABELS "runos;unit" TIMEOUT 60)
    foreach(kind IN ITEMS scanout draw ddc)
        lib_test_disk_policy(app-runos-test-${kind}-check)
        target_include_directories(app-runos-test-${kind}-check PRIVATE ../../src/app-runos)
        target_link_libraries(app-runos-test-${kind}-check PRIVATE x86-core-base)
        target_compile_options(app-runos-test-${kind}-check PRIVATE $<TARGET_PROPERTY:app-runos-product-objects,COMPILE_OPTIONS>
            "$<IF:$<C_COMPILER_ID:MSVC>,/UNDEBUG,-UNDEBUG>")
        add_test(NAME runos.${kind} COMMAND app-runos-test-${kind}-check)
        set_tests_properties(runos.${kind} PROPERTIES LABELS "runos;unit" TIMEOUT 60)
    endforeach()

    add_executable(app-runos-test-resources-check board/resources.c board/usb_serial.c
        product/host_ports.c product/config.c $<TARGET_OBJECTS:app-runos-devices-objects>
        $<TARGET_OBJECTS:app-runos-host-ports-objects> $<TARGET_OBJECTS:app-runos-config-objects>)
    target_include_directories(app-runos-test-resources-check PRIVATE ../../src/app-runos)
    target_link_libraries(app-runos-test-resources-check PRIVATE cfgmgr32 ibmpc-hardware-board-at
        ibmpc-hardware-chip-optical lib-storage exe-nxvm-storage lib-base)
    target_compile_options(app-runos-test-resources-check PRIVATE $<TARGET_PROPERTY:app-runos-product-objects,COMPILE_OPTIONS>
        "$<IF:$<C_COMPILER_ID:MSVC>,/UNDEBUG,-UNDEBUG>")
    add_executable(app-runos-test-optical-window storage/optical.c $<TARGET_OBJECTS:app-runos-devices-objects>)
    target_include_directories(app-runos-test-optical-window PRIVATE ../../src/app-runos)
    target_compile_options(app-runos-test-optical-window PRIVATE $<TARGET_PROPERTY:app-runos-test-resources-check,COMPILE_OPTIONS>)
    target_link_libraries(app-runos-test-optical-window PRIVATE ibmpc-hardware-board-at ibmpc-hardware-chip-optical lib-storage lib-base)
    add_test(NAME runos.optical-window COMMAND app-runos-test-optical-window)
    set_tests_properties(runos.optical-window PROPERTIES LABELS "runos;integration" TIMEOUT 60)
    lib_test_disk_policy(app-runos-test-resources-check)
    add_test(NAME runos.resources COMMAND app-runos-test-resources-check)
    set_tests_properties(runos.resources PROPERTIES LABELS "runos;unit" TIMEOUT 60)
    if(TARGET build-unit-tests)
        add_dependencies(build-unit-tests app-runos-test-resources-check app-runos-test-scanout-check app-runos-test-ddc-check app-runos-test-draw-check)
    endif()

    function(app_runos_test_integration name)
        set(target app-runos-test-${name}-check)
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
    app_runos_test_integration(service integration/machine/busy.c integration/machine/wake.c)
    set(display_objects $<TARGET_OBJECTS:app-runos-display-objects>)
    app_runos_test_integration(control $<TARGET_OBJECTS:app-runos-devices-objects>
        $<TARGET_OBJECTS:app-runos-capture-objects> $<TARGET_OBJECTS:app-runos-control-objects> $<TARGET_OBJECTS:app-runos-gpu-objects> $<TARGET_OBJECTS:app-runos-power-objects>
        $<TARGET_OBJECTS:app-runos-scanout-objects> $<TARGET_OBJECTS:app-runos-bus-objects> ${display_objects})
    target_link_libraries(app-runos-test-control-check PRIVATE d3d11 winmm ibmpc-hardware-adapter ibmpc-hardware-chip-optical ibmpc-hardware-chip-svga ibmpc-hardware-chip-uart16550 ibmpc-hardware-ata-dma emulator-machine kvm-base ibmpc-hardware-board-base)
    target_link_libraries(app-runos-test-service-check PRIVATE ibmpc-hardware-chip-svga ibmpc-hardware-board-base ibmpc-hardware-chip-uart16550)

    find_program(runos_nasm nasm REQUIRED)
    set(probe_dir "${CMAKE_CURRENT_SOURCE_DIR}/integration/firmware")
    set(bar_source "${CMAKE_CURRENT_SOURCE_DIR}/integration/machine/bar.asm")
    set(bar_payload "${CMAKE_CURRENT_BINARY_DIR}/bar_code.c")
    add_custom_command(OUTPUT "${bar_payload}"
        COMMAND "${runos_nasm}" -f bin "${bar_source}" -o bar.bin
        COMMAND "${CMAKE_COMMAND}" "-DROM=bar.bin" "-DPAYLOAD=${bar_payload}"
            -P "${probe_dir}/pack.cmake"
        DEPENDS "${bar_source}" "${probe_dir}/pack.cmake" VERBATIM)
    target_sources(app-runos-test-service-check PRIVATE integration/machine/power.c $<TARGET_OBJECTS:app-runos-power-objects>
        integration/machine/bar.c $<TARGET_OBJECTS:app-runos-bus-objects> ${display_objects} "${bar_payload}")
    add_test(NAME runos.bar COMMAND app-runos-test-service-check bar)
    set_tests_properties(runos.bar PROPERTIES LABELS "runos;integration" TIMEOUT 60 RUN_SERIAL TRUE)
    if(MINGW)
        target_link_options(app-runos-test-service-check PRIVATE LINKER:--wrap=WHvRunVirtualProcessor
            LINKER:--wrap=WHvUnmapGpaRange)
    endif()
    target_include_directories(app-runos-test-service-check PRIVATE integration/machine)
    set(header "${CMAKE_CURRENT_BINARY_DIR}/memory_rom.h")
    add_custom_command(OUTPUT "${header}"
        COMMAND "${runos_nasm}" -f bin "${probe_dir}/memory.asm" -o memory.rom
        COMMAND "${CMAKE_COMMAND}" "-DROM=memory.rom" "-DHEADER=${header}" -P "${probe_dir}/pack.cmake"
        DEPENDS "${probe_dir}/memory.asm" "${probe_dir}/pack.cmake" VERBATIM)
    add_executable(app-runos-test-memory-check integration/firmware/check.c integration/firmware/serial.c
        $<TARGET_OBJECTS:app-runos-memory-objects> $<TARGET_OBJECTS:app-runos-power-objects> "${header}" $<TARGET_OBJECTS:app-runos-firmware> $<TARGET_OBJECTS:app-runos-vbe>)
    add_dependencies(app-runos-test-memory-check app-runos-roms)
    set_target_properties(app-runos-test-memory-check PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/src/app-runos")
    target_include_directories(app-runos-test-memory-check PRIVATE ../../src/app-runos "${CMAKE_CURRENT_BINARY_DIR}")
    target_compile_options(app-runos-test-memory-check PRIVATE $<TARGET_PROPERTY:app-runos-product-objects,COMPILE_OPTIONS>
        "$<IF:$<C_COMPILER_ID:MSVC>,/UNDEBUG,-UNDEBUG>")
    x86_core_select_machine(app-runos-test-memory-check x86-core-whp)
    target_link_libraries(app-runos-test-memory-check PRIVATE x86-core-machine-api ibmpc-hardware-board-base
        ibmpc-hardware-chip-uart16550 lib-storage lib-base exe-nxvm-storage)
    add_test(NAME runos.memory COMMAND app-runos-test-memory-check)
    add_test(NAME runos.acpi COMMAND app-runos-test-memory-check acpi)
    add_test(NAME runos.acpi-4g COMMAND app-runos-test-memory-check acpi 4096)
    set_tests_properties(runos.memory runos.acpi runos.acpi-4g PROPERTIES LABELS "runos;integration" TIMEOUT 60 RUN_SERIAL TRUE)

    add_executable(app-runos-test-monitor-check integration/product/monitor.c ../../src/app-runos/board/boot.c
        ${runos_all_objects})
    target_include_directories(app-runos-test-monitor-check PRIVATE ../../src/app-runos)
    target_compile_options(app-runos-test-monitor-check PRIVATE "$<TARGET_PROPERTY:app-runos-product-objects,COMPILE_OPTIONS>")
    x86_core_select_machine(app-runos-test-monitor-check x86-core-whp)
    shared_register_machine_link_check(x86-core-whp app-runos)

    # Manual offline qualification requires owner media and Windows attach rights.
    add_executable(app-runos-test-native-check EXCLUDE_FROM_ALL integration/product/native.c)
    target_link_libraries(app-runos-test-native-check PRIVATE lib-base user32 gdi32)
    if(REPOSITORY_QUALIFICATION_DIR)
        foreach(kind IN ITEMS dos graphics qualify pci linear native sp2)
            add_test(NAME runos.guest-${kind}
                COMMAND node "${CMAKE_CURRENT_SOURCE_DIR}/integration/product/windows.cjs"
                    "${kind}" "$<TARGET_FILE:app-runos>" "$<TARGET_FILE:app-runos-test-native-check>"
                    "${REPOSITORY_QUALIFICATION_DIR}/runos-${kind}" "${repository_test_host}")
            set_tests_properties(runos.guest-${kind} PROPERTIES
                LABELS "runos;integration;desktop" WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
                TIMEOUT 190 RUN_SERIAL TRUE)
            # Separate CTest processes cannot enforce RUN_SERIAL across guest probes.
            if(kind MATCHES "^(graphics|linear|native|sp2)$")
                set_tests_properties(runos.guest-${kind} PROPERTIES RESOURCE_LOCK native_desktop)
            endif()
        endforeach()
    endif()
    target_compile_options(app-runos-test-native-check PRIVATE $<TARGET_PROPERTY:app-runos-product-objects,COMPILE_OPTIONS>)
    if(MINGW)
        target_link_options(app-runos-test-native-check PRIVATE -municode)
    endif()

    add_executable(app-runos-test-mount-check EXCLUDE_FROM_ALL integration/storage/mount.c)
    target_link_libraries(app-runos-test-mount-check PRIVATE lib-types virtdisk uuid user32)
    target_compile_options(app-runos-test-mount-check PRIVATE $<TARGET_PROPERTY:app-runos-product-objects,COMPILE_OPTIONS>)
    if(MINGW)
        target_link_options(app-runos-test-mount-check PRIVATE -municode)
    endif()

    add_executable(app-runos-test-vhd-check storage/vhd.c $<TARGET_OBJECTS:app-runos-vhd-objects>)
    target_include_directories(app-runos-test-vhd-check PRIVATE ../../src/app-runos)
    target_link_libraries(app-runos-test-vhd-check PRIVATE lib-storage)
    target_compile_options(app-runos-test-vhd-check PRIVATE $<TARGET_PROPERTY:app-runos-product-objects,COMPILE_OPTIONS>
        "$<IF:$<C_COMPILER_ID:MSVC>,/UNDEBUG,-UNDEBUG>")
    if(TARGET build-integration-tests)
        add_dependencies(build-integration-tests app-runos-test-vhd-check app-runos-test-optical-window)
    endif()
    add_test(NAME runos.vhd COMMAND node
        "${CMAKE_CURRENT_LIST_DIR}/storage/fixed.cjs" "$<TARGET_FILE:app-runos-test-vhd-check>")
    set_tests_properties(runos.vhd PROPERTIES LABELS "runos;integration" TIMEOUT 60)
    add_test(NAME runos.lease COMMAND node
        "${CMAKE_CURRENT_LIST_DIR}/integration/product/lease.cjs" "$<TARGET_FILE:app-runos>" "${runos_nasm}" "${repository_test_host}")
    set_tests_properties(runos.lease PROPERTIES LABELS "runos;integration" TIMEOUT 60 RUN_SERIAL TRUE)

    # Keep interrupted disk tests outside the Ninja cache.
    set(disk_work "${REPOSITORY_QUALIFICATION_DIR}")
    if(NOT disk_work)
        set(disk_work "${NXVM_TEMP}/current")
    endif()
    set_tests_properties(runos.vhd runos.lease runos.optical-window PROPERTIES WORKING_DIRECTORY "${disk_work}")

    add_test(NAME runos.console COMMAND node
        "${CMAKE_CURRENT_LIST_DIR}/integration/product/post.cjs" "$<TARGET_FILE:app-runos-test-monitor-check>" monitor)
    set_tests_properties(runos.console PROPERTIES LABELS "runos;integration" TIMEOUT 60 RUN_SERIAL TRUE)

    add_executable(app-runos-test-probe-check $<TARGET_OBJECTS:app-runos-test-probe-fixture> $<TARGET_OBJECTS:app-runos-probe-objects>)
    target_include_directories(app-runos-test-probe-check PRIVATE ../../src/app-runos)
    target_compile_options(app-runos-test-probe-check PRIVATE "$<TARGET_PROPERTY:app-runos-product-objects,COMPILE_OPTIONS>")
    x86_core_select_machine(app-runos-test-probe-check x86-core-whp)
    target_link_libraries(app-runos-test-probe-check PRIVATE x86-core-machine-api)
    test_fixture_object(app-runos-test-probe-fixture
        integration/product/probe.c app-runos-test-probe-check)
    test_fixture_object(app-runos-test-host-fixture
        integration/product/main.c app-runos-test-monitor-check)
    set(post_program app-runos)
    set(post_host "${repository_test_host}")
    if(MINGW AND CMAKE_C_COMPILER_ID STREQUAL "GNU")
        add_executable(app-runos-test-post-check ${runos_all_objects}
            $<TARGET_OBJECTS:app-runos-firmware> $<TARGET_OBJECTS:app-runos-vbe>)
        x86_core_select_machine(app-runos-test-post-check x86-core-whp)
        set(post_program app-runos-test-post-check)
        set(post_host "")
        set_target_properties(${post_program} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "$<TARGET_FILE_DIR:app-runos>")
        add_dependencies(${post_program} app-runos-roms)
        target_sources(app-runos-test-host-fixture PRIVATE integration/product/no_optical.c)
        foreach(probe IN ITEMS app-runos-test-monitor-check app-runos-test-post-check)
            target_include_directories(${probe} PRIVATE ../../src/app-runos)
            target_compile_options(${probe} PRIVATE -Wall -Wextra -Wpedantic -Werror)
            target_link_options(${probe} PRIVATE LINKER:--wrap=app_runos_storage_optical_discover)
        endforeach()
    endif()
    foreach(probe IN ITEMS app-runos-test-monitor-check app-runos-test-post-check)
        if(TARGET ${probe})
            target_sources(${probe} PRIVATE $<TARGET_OBJECTS:app-runos-test-host-fixture>)
            target_link_libraries(${probe} PRIVATE exe-nxvm-config exe-nxvm-product)
            target_link_libraries(${probe} PRIVATE d3d11 winmm cfgmgr32 ibmpc-hardware-chip-optical
                ibmpc-hardware-chip-svga ibmpc-hardware-ata-dma ibmpc-hardware-chip-uart16550
                lib-storage exe-nxvm-storage lib-ini lib-base x86-core-machine-api emulator-product ibmpc-product-hotkey
                ibmpc-hardware-board-base ibmpc-hardware-adapter)
        endif()
    endforeach()
    add_test(NAME runos.post COMMAND node
        "${CMAKE_CURRENT_LIST_DIR}/integration/product/post.cjs" "$<TARGET_FILE:${post_program}>" ${post_host})
    set_tests_properties(runos.post PROPERTIES LABELS "runos;integration" TIMEOUT 60 RUN_SERIAL TRUE)
    add_test(NAME runos.machine COMMAND app-runos-test-probe-check --check-machine)
    set_tests_properties(runos.machine PROPERTIES LABELS "runos;integration" TIMEOUT 60)
    app_runos_test_check(rom app-runos-test-probe-check --check-rom 0 rom)

    if(MINGW AND CMAKE_C_COMPILER_ID STREQUAL "GNU")
        target_compile_definitions(app-runos-test-vhd-check PRIVATE APP_RUNOS_TEST_STORAGE_FAULTS=1)
        target_link_options(app-runos-test-vhd-check PRIVATE
            LINKER:--wrap=fwrite LINKER:--wrap=fflush LINKER:--wrap=fclose)
        add_executable(app-runos-test-cleanup-check integration/machine/cleanup.c
            $<TARGET_OBJECTS:app-runos-test-probe-fixture> $<TARGET_OBJECTS:app-runos-probe-objects>)
        target_include_directories(app-runos-test-cleanup-check PRIVATE ../../src/app-runos)
        x86_core_select_machine(app-runos-test-cleanup-check x86-core-whp)
        target_link_libraries(app-runos-test-cleanup-check PRIVATE x86-core-machine-api)
        target_compile_options(app-runos-test-cleanup-check PRIVATE -Wall -Wextra -Wpedantic -Werror)
        target_link_options(app-runos-test-cleanup-check PRIVATE
            LINKER:--wrap=WHvCreateVirtualProcessor LINKER:--wrap=WHvDeletePartition)
        foreach(fault IN ITEMS create once always)
            app_runos_test_check(cleanup.${fault} app-runos-test-cleanup-check --check-rom 1 ${fault})
            set_tests_properties(runos.cleanup.${fault} PROPERTIES ENVIRONMENT "RUNOS_FAULT=${fault}")
        endforeach()
        if(TARGET build-integration-tests)
            add_dependencies(build-integration-tests app-runos-test-cleanup-check)
        endif()
    endif()

    if(TARGET build-unit-tests)
        # Keep root test-only link flags off the production binary.
        add_custom_target(app-runos-test-binaries DEPENDS app-runos)
        add_dependencies(build-unit-tests app-runos-test-binaries)
        add_dependencies(build-integration-tests app-runos ${post_program}
            app-runos-test-probe-check app-runos-test-monitor-check app-runos-test-memory-check
            app-runos-test-native-check app-runos-test-mount-check)
    endif()
endif()
