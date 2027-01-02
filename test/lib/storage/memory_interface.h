#ifndef LIB_STORAGE_TEST_MEMORY_INTERFACE_H
#define LIB_STORAGE_TEST_MEMORY_INTERFACE_H

#include "lib/types/file_interface.h"
#include "lib/types/scalar_interface.h"

/* One borrowed byte span per test process. Each open has its own cursor. */
void lib_storage_test_memory_init(lib_u8 *bytes, lib_size capacity, lib_size length);
lib_c_file *lib_storage_test_memory_open(const char *mode);
lib_size lib_storage_test_memory_read(void *bytes, lib_size size, lib_size count, lib_c_file *file);
lib_size lib_storage_test_memory_write(const void *bytes, lib_size size, lib_size count, lib_c_file *file);
lib_i32 lib_storage_test_memory_seek(lib_c_file *file, lib_i64 offset, lib_i32 origin);
lib_i64 lib_storage_test_memory_tell(lib_c_file *file);
lib_i32 lib_storage_test_memory_close(lib_c_file *file);

#endif
