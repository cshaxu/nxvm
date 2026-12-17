if(REPOSITORY_BUILD_WHP)
    add_library(runos-object OBJECT src/product/main.c src/board/pc.c src/board/boot.c src/board/input.c
        src/machine/probe.c src/machine/session.c src/machine/driver.c src/machine/heartbeat.c)
    target_link_libraries(runos-object PRIVATE x86-core-base emulator-machine x86-nxvm-board-base x86-nxvm-machine-conversion)
    if(MSVC)
        target_compile_options(runos-object PRIVATE /W4 /WX)
    else()
        target_compile_options(runos-object PRIVATE -Wall -Wextra -Wpedantic -Werror)
    endif()

    add_executable(runos $<TARGET_OBJECTS:runos-object>)
    x86_core_select_machine(runos x86-core-whp)
    target_link_libraries(runos PRIVATE x86-core-machine-api emulator-machine x86-nxvm-board-base x86-nxvm-machine-conversion)
endif()

add_subdirectory(test)
