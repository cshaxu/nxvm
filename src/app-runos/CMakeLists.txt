if(REPOSITORY_BUILD_WHP)
    # The product, backend link check and fixtures consume the same objects.
    function(app_runos_objects group)
        set(target app-runos-${group}-objects)
        add_library(${target} OBJECT ${ARGN})
        target_link_libraries(${target} PRIVATE x86-core-base emulator-product-monitor
            ibmpc-product-hotkey ibmpc-hardware-board-base ibmpc-hardware-adapter)
        if(MSVC)
            target_compile_options(${target} PRIVATE /W4 /WX)
        else()
            target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Werror)
        endif()
    endfunction()
    app_runos_objects(host-ports product/host_ports.c)
    app_runos_objects(config product/config.c)
    app_runos_objects(product product/main.c product/controls.c
        board/media.c machine/session.c)
    app_runos_objects(vhd storage/vhd.c)
    app_runos_objects(scanout machine/scanout.c)
    app_runos_objects(probe machine/probe.c)
    app_runos_objects(power board/power.c board/ports.c)
    app_runos_objects(bus board/pci.c board/transfer.c board/bar.c board/net.c board/peer.c)
    app_runos_objects(display board/display.c board/control.c)
    app_runos_objects(capture machine/console.c)
    app_runos_objects(devices board/usb_serial.c storage/optical.c)
    app_runos_objects(control board/input.c
        board/ide.c board/optical_pci.c board/ohci.c machine/driver.c machine/heartbeat.c)
    set_source_files_properties(machine/gpu.c PROPERTIES COMPILE_DEFINITIONS COBJMACROS)
    # Compile the fixed host programs once for both the product and fixtures.
    add_executable(app-runos-shaders "${PROJECT_SOURCE_DIR}/tools/runos/shaders.c")
    target_compile_options(app-runos-shaders PRIVATE "$<TARGET_PROPERTY:app-runos-product-objects,COMPILE_OPTIONS>")
    target_compile_definitions(app-runos-shaders PRIVATE _CRT_SECURE_NO_WARNINGS)
    if(MINGW)
        target_link_options(app-runos-shaders PRIVATE -municode)
    endif()
    target_link_libraries(app-runos-shaders PRIVATE d3dcompiler)
    set(shaders "${CMAKE_CURRENT_BINARY_DIR}/runos_shaders.h")
    add_custom_command(OUTPUT "${shaders}"
        COMMAND app-runos-shaders "${shaders}"
        DEPENDS app-runos-shaders machine/strip.hlsl machine/stretch.hlsl
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/machine" VERBATIM)
    app_runos_objects(gpu machine/gpu.c "${shaders}")
    target_include_directories(app-runos-gpu-objects PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
    app_runos_objects(memory board/pc.c board/ata.c board/video.c)
    set(runos_all_objects $<TARGET_OBJECTS:app-runos-host-ports-objects>
        $<TARGET_OBJECTS:app-runos-product-objects>
        $<TARGET_OBJECTS:app-runos-config-objects>
        $<TARGET_OBJECTS:app-runos-vhd-objects>
        $<TARGET_OBJECTS:app-runos-scanout-objects>
        $<TARGET_OBJECTS:app-runos-probe-objects>
        $<TARGET_OBJECTS:app-runos-power-objects>
        $<TARGET_OBJECTS:app-runos-bus-objects>
        $<TARGET_OBJECTS:app-runos-display-objects>
        $<TARGET_OBJECTS:app-runos-capture-objects>
        $<TARGET_OBJECTS:app-runos-control-objects>
        $<TARGET_OBJECTS:app-runos-devices-objects>
        $<TARGET_OBJECTS:app-runos-gpu-objects>
        $<TARGET_OBJECTS:app-runos-memory-objects>)
    set(runos_all_objects "${runos_all_objects}" PARENT_SCOPE)
    ibmpc_hardware_firmware_vbe(app-runos-vbe "${CMAKE_CURRENT_SOURCE_DIR}/firmware/display.inc")
    add_library(app-runos-firmware OBJECT firmware/firmware.c firmware/fwcfg.c firmware/acpi.c)
    target_include_directories(app-runos-firmware PRIVATE firmware)
    target_link_libraries(app-runos-firmware PRIVATE x86-core-base lib-storage)
    target_compile_options(app-runos-firmware PRIVATE "$<TARGET_PROPERTY:app-runos-product-objects,COMPILE_OPTIONS>")
    # Firmware provisioning owns the verified pair in assets. Every build
    # tree stages it next to the executable without retaining a second graph.
    set(roms)
    foreach(name IN ITEMS bios.bin vgabios-isavga.bin)
        set(input "${PROJECT_SOURCE_DIR}/assets/runos/${name}")
        set(output "${CMAKE_CURRENT_BINARY_DIR}/runos/${name}")
        add_custom_command(OUTPUT "${output}"
            COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/runos"
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${input}" "${output}"
            DEPENDS "${input}" VERBATIM)
        list(APPEND roms "${output}")
    endforeach()
    add_custom_target(app-runos-roms DEPENDS ${roms})
    add_library(app-runos MODULE ${runos_all_objects} $<TARGET_OBJECTS:app-runos-firmware> $<TARGET_OBJECTS:app-runos-vbe>)
    add_dependencies(app-runos app-runos-roms)
    x86_core_select_machine(app-runos x86-core-whp)
    target_link_libraries(app-runos PRIVATE lib-base d3d11 winmm cfgmgr32 ibmpc-hardware-chip-optical ibmpc-hardware-chip-svga ibmpc-hardware-ata-dma ibmpc-hardware-chip-uart16550 lib-storage x86-core-machine-api emulator-product-monitor ibmpc-product-hotkey ibmpc-hardware-board-base ibmpc-hardware-adapter)
endif()
