add_library(app-mynes-product STATIC
    config.c
    command.c)
target_include_directories(app-mynes-product PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(app-mynes-product PUBLIC emulator-machine emulator-session emulator-product
    app-mynes-core-protocol lib-storage lib-base PRIVATE emulator-snapshot)
app_mynes_enable_strict_warnings(app-mynes-product)

add_library(app-mynes-product-composition STATIC composition.c)
target_include_directories(app-mynes-product-composition PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(app-mynes-product-composition PUBLIC app-mynes-product app-mynes-machine-driver emulator-product)
app_mynes_enable_strict_warnings(app-mynes-product-composition)

add_library(app-mynes MODULE main.c)
target_link_libraries(app-mynes PRIVATE app-mynes-product-composition)
if(MINGW)
    add_custom_command(TARGET app-mynes POST_BUILD
        COMMAND "${CMAKE_STRIP}" --strip-all "$<TARGET_FILE:app-mynes>"
        VERBATIM)
endif()
app_mynes_enable_strict_warnings(app-mynes)
repository_publish_product(mynes app-mynes)
