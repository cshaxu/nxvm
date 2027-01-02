#ifndef LIB_STORAGE_TEST_CLOSE_PROBE_H
#define LIB_STORAGE_TEST_CLOSE_PROBE_H

#include "lib/types/scalar_interface.h"

void lib_storage_test_attach(const char *path, lib_u8 *bytes, lib_size capacity);
extern lib_status lib_storage_test_reader_status, lib_storage_test_close_status;
extern lib_u32 lib_storage_test_closes;

#endif
