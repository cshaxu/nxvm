add_library(app-myraidenii-product STATIC config.c composition.c)
target_include_directories(app-myraidenii-product PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/../..")
target_link_libraries(app-myraidenii-product PUBLIC lib-audio-pcm lib-base emulator-product app-myraidenii-machine
    lib-storage lib-types PRIVATE lib-ini)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(app-myraidenii-product PRIVATE -Wall -Wextra -Wpedantic -Werror)
elseif(MSVC)
    target_compile_options(app-myraidenii-product PRIVATE /W4 /WX)
endif()

add_executable(app-myraidenii main.c)
set_target_properties(app-myraidenii PROPERTIES OUTPUT_NAME myraidenii_0_0_0007)
target_link_libraries(app-myraidenii PRIVATE app-myraidenii-product)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(app-myraidenii PRIVATE -Wall -Wextra -Wpedantic -Werror)
    target_link_options(app-myraidenii PRIVATE "$<$<CONFIG:Release>:-Wl,--strip-debug>")
elseif(MSVC)
    target_compile_options(app-myraidenii PRIVATE /W4 /WX)
endif()

if(COMMAND repository_publish_product)
    repository_publish_product(myraidenii app-myraidenii
        "$<TARGET_FILE_BASE_NAME:app-myraidenii>_${PROJECT_ARTIFACT_ARCHITECTURE}.exe")
endif()
