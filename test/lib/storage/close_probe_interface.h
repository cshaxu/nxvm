#ifndef LIB_STORAGE_TEST_CLOSE_PROBE_H
#define LIB_STORAGE_TEST_CLOSE_PROBE_H

#include "lib/storage/file_interface.h"
#include "lib/types/test_interface.h"

static lib_status lib_storage_test_close_status;
static lib_u32 lib_storage_test_closes;

static lib_status lib_storage_test_close_writer(lib_storage_file_writer **writer)
{
    if (*writer == LIB_NULL) return LIB_STATUS_OK;
    ++lib_storage_test_closes;
    lib_test_assert(lib_storage_file_writer_close(writer) == LIB_STATUS_OK);
    return lib_storage_test_close_status;
}

static lib_status lib_storage_test_close_reader(lib_storage_file_reader **reader)
{
    ++lib_storage_test_closes;
    lib_test_assert(lib_storage_file_reader_close(reader) == LIB_STATUS_OK);
    return lib_storage_test_close_status;
}

#define lib_storage_file_writer_close lib_storage_test_close_writer
#define lib_storage_file_reader_close lib_storage_test_close_reader

#endif
