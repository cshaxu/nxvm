add_library(app-mynes-machine-driver STATIC
    driver.c
    media.c
    debug.c)
target_include_directories(app-mynes-machine-driver PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(app-mynes-machine-driver PUBLIC app-mynes-core-hardware emulator-machine lib-storage lib-audio-pcm)
app_mynes_enable_strict_warnings(app-mynes-machine-driver)
