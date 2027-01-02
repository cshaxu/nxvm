#ifndef LIB_STORAGE_TEST_WRITER_INTERFACE_H
#define LIB_STORAGE_TEST_WRITER_INTERFACE_H

#include "lib/storage/file_interface.h"

extern lib_storage_file_writer lib_storage_test_writer;
extern lib_size lib_storage_test_write_limit;
extern lib_i32 lib_storage_test_flush_result;
extern lib_u32 lib_storage_test_write_count, lib_storage_test_flush_count;
extern lib_bool lib_storage_test_write_error;

#endif
