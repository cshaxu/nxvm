add_library(mynes-app STATIC
    config.c
    command.c)
target_include_directories(mynes-app PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(mynes-app PUBLIC emulator-machine emulator-session emulator-product
    mynes-core-protocol storage base PRIVATE app-utils-snapshot app-utils-ini)
mynes_enable_strict_warnings(mynes-app)

add_library(mynes-app-composition STATIC composition.c)
target_include_directories(mynes-app-composition PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(mynes-app-composition PUBLIC mynes-app mynes-machine-driver emulator-product)
mynes_enable_strict_warnings(mynes-app-composition)

add_executable(mynes-0-0-0044 main.c)
set_target_properties(mynes-0-0-0044 PROPERTIES OUTPUT_NAME mynes_0_0_0044)
target_link_libraries(mynes-0-0-0044 PRIVATE mynes-app-composition)
if(MINGW)
    add_custom_command(TARGET mynes-0-0-0044 POST_BUILD
        COMMAND "${CMAKE_STRIP}" --strip-all "$<TARGET_FILE:mynes-0-0-0044>"
        VERBATIM)
endif()
mynes_enable_strict_warnings(mynes-0-0-0044)
# assets/mynes owns the sole editable startup configuration.  Copy it beside
# a build-tree executable for local runs without creating a second template.
configure_file(${CMAKE_SOURCE_DIR}/assets/mynes/mynes.ini
    ${CMAKE_CURRENT_BINARY_DIR}/mynes.ini COPYONLY)

repository_publish_product(mynes mynes-0-0-0044
    "$<TARGET_FILE_BASE_NAME:mynes-0-0-0044>_${PROJECT_ARTIFACT_ARCHITECTURE}.exe")
