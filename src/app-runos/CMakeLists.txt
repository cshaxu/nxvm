if(REPOSITORY_BUILD_WHP)
    # The product, backend link check and fixtures consume the same objects.
    function(runos_objects group)
        set(target runos-${group}-objects)
        add_library(${target} OBJECT ${ARGN})
        target_link_libraries(${target} PRIVATE x86-core-base emulator-product
            x86-ibmpc-product-keyboard x86-nxvm-board-base x86-nxvm-machine-conversion)
        if(MSVC)
            target_compile_options(${target} PRIVATE /W4 /WX)
        else()
            target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Werror)
        endif()
    endfunction()
    runos_objects(product product/main.c product/config.c product/controls.c
        board/media.c board/input.c machine/session.c machine/console.c)
    runos_objects(vhd storage/vhd.c)
    runos_objects(scanout machine/scanout.c)
    runos_objects(probe machine/probe.c)
    runos_objects(power board/power.c board/ports.c)
    runos_objects(bus board/pci.c board/transfer.c board/bar.c)
    runos_objects(display board/display.c)
    runos_objects(control board/ide.c board/atapi.c board/mmc.c board/scsi.c board/usb_disc.c board/ohci.c storage/optical.c machine/driver.c machine/heartbeat.c)
    runos_objects(memory board/pc.c board/ata.c board/video.c)
    set(runos_all_objects $<TARGET_OBJECTS:runos-product-objects>
        $<TARGET_OBJECTS:runos-vhd-objects>
        $<TARGET_OBJECTS:runos-scanout-objects>
        $<TARGET_OBJECTS:runos-probe-objects>
        $<TARGET_OBJECTS:runos-power-objects>
        $<TARGET_OBJECTS:runos-bus-objects>
        $<TARGET_OBJECTS:runos-display-objects>
        $<TARGET_OBJECTS:runos-control-objects>
        $<TARGET_OBJECTS:runos-memory-objects>)
    set(runos_all_objects "${runos_all_objects}" PARENT_SCOPE)
    find_program(runos_nasm nasm REQUIRED)
    set(vbe_source "${CMAKE_CURRENT_SOURCE_DIR}/firmware/vbe.asm")
    set(vbe_tool "${PROJECT_SOURCE_DIR}/tools/runos/vbe.cmake")
    set(vbe_image "${CMAKE_CURRENT_BINARY_DIR}/vbe.c")
    add_custom_command(OUTPUT "${vbe_image}"
        COMMAND "${CMAKE_COMMAND}" "-DNASM=${runos_nasm}" "-DINPUT=${vbe_source}"
            "-DOUTPUT=${vbe_image}" -P "${vbe_tool}"
        DEPENDS "${vbe_source}" "${vbe_tool}" "${runos_nasm}" VERBATIM)
    add_library(runos-firmware OBJECT firmware/firmware.c firmware/fwcfg.c firmware/acpi.c)
    add_library(runos-vbe OBJECT "${vbe_image}")
    target_include_directories(runos-vbe PRIVATE firmware)
    target_link_libraries(runos-vbe PRIVATE x86-core-base)
    target_compile_options(runos-vbe PRIVATE "$<TARGET_PROPERTY:runos-product-objects,COMPILE_OPTIONS>")
    target_include_directories(runos-firmware PRIVATE firmware)
    target_link_libraries(runos-firmware PRIVATE x86-core-base)
    target_compile_options(runos-firmware PRIVATE "$<TARGET_PROPERTY:runos-product-objects,COMPILE_OPTIONS>")
    # Firmware provisioning owns the verified pair in assets. Every build
    # tree stages it next to the executable without retaining a second graph.
    set(roms)
    foreach(name IN ITEMS bios.bin vgabios-isavga.bin)
        set(input "${PROJECT_SOURCE_DIR}/assets/runos/${name}")
        set(output "${CMAKE_CURRENT_BINARY_DIR}/${name}")
        add_custom_command(OUTPUT "${output}"
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${input}" "${output}"
            DEPENDS "${input}" VERBATIM)
        list(APPEND roms "${output}")
    endforeach()
    add_custom_target(runos-roms DEPENDS ${roms})
    add_executable(runos ${runos_all_objects} $<TARGET_OBJECTS:runos-firmware> $<TARGET_OBJECTS:runos-vbe>)
    add_dependencies(runos runos-roms)
    x86_core_select_machine(runos x86-core-whp)
    target_link_libraries(runos PRIVATE x86-nxvm-ata-dma x86-nxvm-chip-uart16550 storage bcrypt x86-core-machine-api emulator-product x86-ibmpc-product-keyboard x86-nxvm-board-base x86-nxvm-machine-conversion)
endif()
