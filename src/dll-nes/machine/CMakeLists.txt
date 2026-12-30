add_library(dll-nes-machine-driver STATIC
    driver.c
    media.c
    debug.c)
target_include_directories(dll-nes-machine-driver PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(dll-nes-machine-driver PUBLIC dll-nes-core-hardware emulator-machine lib-storage lib-audio-pcm)
dll_nes_enable_strict_warnings(dll-nes-machine-driver)
