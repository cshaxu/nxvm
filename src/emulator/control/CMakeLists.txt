add_library(emulator-control control.c)
target_include_directories(emulator-control PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../..)
target_link_libraries(emulator-control PUBLIC lib-console lib-console-broker)
