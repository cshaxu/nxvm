if(REPOSITORY_BUILD_WHP)
    add_library(runos-object OBJECT product/main.c product/config.c product/controls.c storage/vhd.c board/pc.c board/power.c
        board/pci.c board/bar.c board/transfer.c board/ide.c board/ata.c board/media.c board/video.c board/display.c board/input.c
        machine/probe.c machine/session.c machine/console.c machine/scanout.c machine/driver.c machine/heartbeat.c)
    target_link_libraries(runos-object PRIVATE x86-core-base emulator-product x86-ibmpc-product-keyboard x86-nxvm-board-base x86-nxvm-machine-conversion)
    if(MSVC)
        target_compile_options(runos-object PRIVATE /W4 /WX)
    else()
        target_compile_options(runos-object PRIVATE -Wall -Wextra -Wpedantic -Werror)
    endif()

    add_library(runos-firmware OBJECT firmware/firmware.c firmware/fwcfg.c firmware/acpi.c)
    target_link_libraries(runos-firmware PRIVATE x86-core-base)
    target_compile_options(runos-firmware PRIVATE "$<TARGET_PROPERTY:runos-object,COMPILE_OPTIONS>")
    add_executable(runos $<TARGET_OBJECTS:runos-object> $<TARGET_OBJECTS:runos-firmware>)
    x86_core_select_machine(runos x86-core-whp)
    target_link_libraries(runos PRIVATE storage bcrypt x86-core-machine-api emulator-product x86-ibmpc-product-keyboard x86-nxvm-board-base x86-nxvm-machine-conversion)
endif()
