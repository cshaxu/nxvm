add_library(app-nes-core-protocol STATIC opcode.c)
target_include_directories(app-nes-core-protocol PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(app-nes-core-protocol PUBLIC lib-types)
app_nes_enable_strict_warnings(app-nes-core-protocol)

add_library(app-nes-core-hardware STATIC
    apu.c
    cartridge.c
    controller.c
    snapshot.c
    ppu.c
    bus.c
    cpu.c
    machine.c)
target_include_directories(app-nes-core-hardware PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(app-nes-core-hardware PUBLIC app-nes-core-protocol)
app_nes_enable_strict_warnings(app-nes-core-hardware)
