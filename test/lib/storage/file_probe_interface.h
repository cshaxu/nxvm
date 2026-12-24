#ifndef LIB_STORAGE_TEST_FILE_PROBE_INTERFACE_H
#define LIB_STORAGE_TEST_FILE_PROBE_INTERFACE_H

#include "lib/types/file_interface.h"
#include "lib/types/scalar_interface.h"

void lib_storage_test_check_utf8_file(const char *path);
lib_c_file *lib_storage_test_open_binary(const char *path);
lib_bool lib_storage_test_remove_file(const char *path);

#endif
