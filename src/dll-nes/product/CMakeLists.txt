add_library(dll-nes-product STATIC
    config.c
    command.c)
target_include_directories(dll-nes-product PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(dll-nes-product PUBLIC emulator-machine emulator-session emulator-product-monitor
    dll-nes-core-protocol lib-storage lib-base PRIVATE emulator-snapshot)
dll_nes_enable_strict_warnings(dll-nes-product)

add_library(dll-nes-product-composition STATIC composition.c)
target_include_directories(dll-nes-product-composition PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(dll-nes-product-composition PUBLIC dll-nes-product dll-nes-machine-driver emulator-product-monitor)
dll_nes_enable_strict_warnings(dll-nes-product-composition)

add_library(dll-nes MODULE main.c)
target_link_libraries(dll-nes PRIVATE dll-nes-product-composition)
if(MINGW)
    add_custom_command(TARGET dll-nes POST_BUILD
        COMMAND "${CMAKE_STRIP}" --strip-all "$<TARGET_FILE:dll-nes>"
        VERBATIM)
endif()
dll_nes_enable_strict_warnings(dll-nes)
repository_publish_product(mynes dll-nes)
