if(REPOSITORY_BUILD_WHP)
    add_library(runos-object OBJECT src/product/main.c src/product/config.c src/product/controls.c src/storage/vhd.c src/board/pc.c
        src/board/pci.c src/board/bar.c src/board/transfer.c src/board/ide.c src/board/ata.c src/board/media.c src/board/video.c src/board/display.c src/board/input.c
        src/machine/probe.c src/machine/session.c src/machine/console.c src/machine/scanout.c src/machine/driver.c src/machine/heartbeat.c)
    target_link_libraries(runos-object PRIVATE x86-core-base emulator-product x86-ibmpc-product-keyboard x86-nxvm-board-base x86-nxvm-machine-conversion)
    if(MSVC)
        target_compile_options(runos-object PRIVATE /W4 /WX)
    else()
        target_compile_options(runos-object PRIVATE -Wall -Wextra -Wpedantic -Werror)
    endif()

    add_library(runos-firmware OBJECT src/firmware/firmware.c src/firmware/fwcfg.c)
    target_link_libraries(runos-firmware PRIVATE x86-core-base)
    target_compile_options(runos-firmware PRIVATE "$<TARGET_PROPERTY:runos-object,COMPILE_OPTIONS>")
    add_executable(runos $<TARGET_OBJECTS:runos-object> $<TARGET_OBJECTS:runos-firmware>)
    x86_core_select_machine(runos x86-core-whp)
    target_link_libraries(runos PRIVATE storage bcrypt x86-core-machine-api emulator-product x86-ibmpc-product-keyboard x86-nxvm-board-base x86-nxvm-machine-conversion)
endif()

if(NOT REPOSITORY_PRODUCTS_ONLY)
    add_subdirectory(test)
endif()
