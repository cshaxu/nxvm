add_library(app-nes-machine-driver STATIC
    driver.c
    media.c
    debug.c)
target_include_directories(app-nes-machine-driver PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(app-nes-machine-driver PUBLIC app-nes-core-hardware emulator-machine lib-storage lib-audio-pcm)
app_nes_enable_strict_warnings(app-nes-machine-driver)
