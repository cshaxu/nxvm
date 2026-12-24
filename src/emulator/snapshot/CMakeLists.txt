add_library(emulator-snapshot STATIC snapshot.c)
target_include_directories(emulator-snapshot PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../..)
target_link_libraries(emulator-snapshot PUBLIC emulator-machine PRIVATE lib-storage)
