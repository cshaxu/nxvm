#ifndef LIB_STORAGE_TEST_FAULT_H
#define LIB_STORAGE_TEST_FAULT_H

#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"
#include "lib/types/file_interface.h"
#include "lib/storage/file_interface.h"
#include "cleanup.h"

#include "../types/allocation_interface.h"

static lib_bool lib_storage_test_reject_close;
static lib_u32 lib_storage_test_close_calls;
static lib_i32 lib_storage_test_close_stream(lib_c_file *stream)
{
    lib_i32 result = lib_c_fclose(stream);
    ++lib_storage_test_close_calls;
    return lib_storage_test_reject_close ? LIB_C_EOF : result;
}
#undef lib_c_fclose
#define lib_c_fclose lib_storage_test_close_stream
static lib_bool lib_storage_test_reject_read;
static lib_size lib_storage_test_read_stream(void *bytes, lib_size size, lib_size count, lib_c_file *stream)
{
    lib_test_assert(count != 0u);
    return lib_storage_test_reject_read ? 0u : lib_c_fread(bytes, size, count, stream);
}
#undef lib_c_fread
#define lib_c_fread lib_storage_test_read_stream
static lib_u32 lib_storage_test_write_calls, lib_storage_test_flush_calls, lib_storage_test_fail_write_at;
static lib_bool lib_storage_test_reject_flush;
static lib_size lib_storage_test_write_stream(const void *bytes, lib_size size, lib_size count, lib_c_file *stream)
{
    lib_test_assert(count != 0u);
    if (++lib_storage_test_write_calls == lib_storage_test_fail_write_at) count /= 2u;
    return lib_c_fwrite(bytes, size, count, stream);
}
static lib_i32 lib_storage_test_flush_stream(lib_c_file *stream)
{
    ++lib_storage_test_flush_calls;
    return lib_storage_test_reject_flush ? LIB_C_EOF : lib_c_fflush(stream);
}
#undef lib_c_fwrite
#undef lib_c_fflush
#define lib_c_fwrite lib_storage_test_write_stream
#define lib_c_fflush lib_storage_test_flush_stream
#include "lib/storage/file.h"
static lib_u32 lib_storage_test_seek_calls;
static lib_bool lib_storage_test_reject_seek;
static lib_status lib_storage_test_seek_stream(const lib_storage_file *file, lib_i64 offset, lib_i32 origin)
{
    ++lib_storage_test_seek_calls;
    return lib_storage_test_reject_seek ? LIB_STATUS_IO_ERROR : lib_storage_file_platform_seek(file, offset, origin);
}
#define lib_storage_file_platform_seek lib_storage_test_seek_stream

#endif
