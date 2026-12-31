add_library(app-nes-product STATIC
    config.c
    command.c)
target_include_directories(app-nes-product PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(app-nes-product PUBLIC emulator-machine emulator-session emulator-product-monitor
    app-nes-core-protocol lib-storage lib-base PRIVATE emulator-snapshot)
app_nes_enable_strict_warnings(app-nes-product)

add_library(app-nes-product-composition STATIC composition.c)
target_include_directories(app-nes-product-composition PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(app-nes-product-composition PUBLIC app-nes-product app-nes-machine-driver emulator-product-monitor)
app_nes_enable_strict_warnings(app-nes-product-composition)

add_library(app-nes MODULE main.c)
target_link_libraries(app-nes PRIVATE app-nes-product-composition)
if(MINGW)
    add_custom_command(TARGET app-nes POST_BUILD
        COMMAND "${CMAKE_STRIP}" --strip-all "$<TARGET_FILE:app-nes>"
        VERBATIM)
endif()
app_nes_enable_strict_warnings(app-nes)
repository_publish_product(mynes app-nes)
