add_library(dll-nes-core-protocol STATIC opcode.c)
target_include_directories(dll-nes-core-protocol PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(dll-nes-core-protocol PUBLIC lib-types)
dll_nes_enable_strict_warnings(dll-nes-core-protocol)

add_library(dll-nes-core-hardware STATIC
    apu.c
    cartridge.c
    controller.c
    snapshot.c
    ppu.c
    bus.c
    cpu.c
    machine.c)
target_include_directories(dll-nes-core-hardware PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(dll-nes-core-hardware PUBLIC dll-nes-core-protocol)
dll_nes_enable_strict_warnings(dll-nes-core-hardware)
