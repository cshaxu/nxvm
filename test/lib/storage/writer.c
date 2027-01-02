#include "writer_interface.h"
#include "lib/types/file_interface.h"
#include "lib/types/test_interface.h"

lib_size lib_storage_test_write_limit;
lib_i32 lib_storage_test_flush_result;
lib_u32 lib_storage_test_write_count, lib_storage_test_flush_count;
lib_bool lib_storage_test_write_error;

static lib_size lib_storage_test_write(const void *bytes, lib_size size, lib_size count, lib_c_file *stream)
{
    (void)stream;
    lib_test_assert(bytes && size == 1u);
    ++lib_storage_test_write_count;
    return count > lib_storage_test_write_limit ? lib_storage_test_write_limit : count;
}

#undef lib_c_fwrite
#undef lib_c_fflush
#undef lib_c_ferror
#define lib_c_fwrite lib_storage_test_write
#define lib_c_fflush(stream) ((void)(stream), ++lib_storage_test_flush_count, lib_storage_test_flush_result)
#define lib_c_ferror(stream) ((void)(stream), lib_storage_test_write_error)
#include "lib/storage/file.c"

lib_storage_file_writer lib_storage_test_writer;
