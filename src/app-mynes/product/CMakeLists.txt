add_library(app-mynes-product STATIC
    config.c
    command.c)
target_include_directories(app-mynes-product PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(app-mynes-product PUBLIC emulator-machine emulator-session emulator-product
    app-mynes-core-protocol lib-storage lib-base PRIVATE emulator-snapshot lib-ini)
app_mynes_enable_strict_warnings(app-mynes-product)

add_library(app-mynes-product-composition STATIC composition.c)
target_include_directories(app-mynes-product-composition PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(app-mynes-product-composition PUBLIC app-mynes-product app-mynes-machine-driver emulator-product)
app_mynes_enable_strict_warnings(app-mynes-product-composition)

add_executable(app-mynes main.c)
set_target_properties(app-mynes PROPERTIES OUTPUT_NAME mynes_0_0_0044)
target_link_libraries(app-mynes PRIVATE app-mynes-product-composition)
if(MINGW)
    add_custom_command(TARGET app-mynes POST_BUILD
        COMMAND "${CMAKE_STRIP}" --strip-all "$<TARGET_FILE:app-mynes>"
        VERBATIM)
endif()
app_mynes_enable_strict_warnings(app-mynes)
# assets/mynes owns the sole editable startup configuration.  Copy it beside
# a build-tree executable for local runs without creating a second template.
configure_file(${CMAKE_SOURCE_DIR}/assets/mynes/mynes.ini
    ${CMAKE_CURRENT_BINARY_DIR}/mynes.ini COPYONLY)

repository_publish_product(mynes app-mynes
    "$<TARGET_FILE_BASE_NAME:app-mynes>_${PROJECT_ARTIFACT_ARCHITECTURE}.exe")
