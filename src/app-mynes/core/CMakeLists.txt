add_library(app-mynes-core-protocol STATIC opcode.c)
target_include_directories(app-mynes-core-protocol PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(app-mynes-core-protocol PUBLIC lib-types)
app_mynes_enable_strict_warnings(app-mynes-core-protocol)

add_library(app-mynes-core-hardware STATIC
    apu.c
    cartridge.c
    controller.c
    snapshot.c
    ppu.c
    bus.c
    cpu.c
    machine.c)
target_include_directories(app-mynes-core-hardware PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(app-mynes-core-hardware PUBLIC app-mynes-core-protocol)
app_mynes_enable_strict_warnings(app-mynes-core-hardware)
