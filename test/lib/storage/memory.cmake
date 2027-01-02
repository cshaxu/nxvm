include_guard(GLOBAL)
add_library(lib-test-storage-memory OBJECT "${CMAKE_CURRENT_LIST_DIR}/memory.c")
target_link_libraries(lib-test-storage-memory PRIVATE lib-storage)
lib_test_assertions(lib-test-storage-memory)
