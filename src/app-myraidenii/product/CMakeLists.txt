add_library(myraidenii-product STATIC config.c composition.c)
target_include_directories(myraidenii-product PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/../..")
target_link_libraries(myraidenii-product PUBLIC audio-pcm base emulator-product myraidenii-machine
    storage types PRIVATE app-utils-ini)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(myraidenii-product PRIVATE -Wall -Wextra -Wpedantic -Werror)
elseif(MSVC)
    target_compile_options(myraidenii-product PRIVATE /W4 /WX)
endif()

add_executable(myraidenii-0-0-0007 main.c)
set_target_properties(myraidenii-0-0-0007 PROPERTIES OUTPUT_NAME myraidenii_0_0_0007)
target_link_libraries(myraidenii-0-0-0007 PRIVATE myraidenii-product)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(myraidenii-0-0-0007 PRIVATE -Wall -Wextra -Wpedantic -Werror)
    target_link_options(myraidenii-0-0-0007 PRIVATE "$<$<CONFIG:Release>:-Wl,--strip-debug>")
elseif(MSVC)
    target_compile_options(myraidenii-0-0-0007 PRIVATE /W4 /WX)
endif()

if(COMMAND repository_publish_product)
    repository_publish_product(myraidenii myraidenii-0-0-0007
        "$<TARGET_FILE_BASE_NAME:myraidenii-0-0-0007>_${PROJECT_ARTIFACT_ARCHITECTURE}.exe")
endif()
