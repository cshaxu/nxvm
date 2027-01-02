#ifndef LIB_STORAGE_TEST_FAULT_H
#define LIB_STORAGE_TEST_FAULT_H

#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"
#include "lib/storage/file_interface.h"
#include "lib/storage/file.h"
#include "memory_interface.h"
#include "../types/allocation_interface.h"

static lib_bool lib_storage_test_reject_open, lib_storage_test_writable;
static lib_bool lib_storage_test_reject_close, lib_storage_test_reject_read;
static lib_bool lib_storage_test_reject_flush, lib_storage_test_reject_seek;
static lib_bool lib_storage_test_stream_error;
static lib_u32 lib_storage_test_close_calls, lib_storage_test_seek_calls;
static lib_u32 lib_storage_test_write_calls, lib_storage_test_flush_calls, lib_storage_test_fail_write_at;

static lib_status lib_storage_test_open_stream(const char *path, const char *mode, lib_storage_file *file)
{
    lib_test_assert(path != LIB_NULL);
    lib_storage_test_writable = mode[2] == '+';
    if (lib_storage_test_reject_open) return LIB_STATUS_IO_ERROR;
    file->stream = lib_storage_test_memory_open(mode);
    return LIB_STATUS_OK;
}

static lib_i32 lib_storage_test_close_stream(lib_c_file *stream)
{
    ++lib_storage_test_close_calls;
    lib_storage_test_memory_close(stream);
    return lib_storage_test_reject_close ? LIB_C_EOF : 0;
}

static lib_size lib_storage_test_write_stream(const void *bytes, lib_size size, lib_size count, lib_c_file *stream)
{
    lib_test_assert(count != 0u);
    if (++lib_storage_test_write_calls == lib_storage_test_fail_write_at) count /= 2u;
    return lib_storage_test_memory_write(bytes, size, count, stream);
}

static lib_status lib_storage_test_seek_stream(const lib_storage_file *file, lib_i64 offset, lib_i32 origin)
{
    ++lib_storage_test_seek_calls;
    if (lib_storage_test_reject_seek) return LIB_STATUS_IO_ERROR;
    return lib_storage_test_memory_seek(file->stream, offset, origin);
}

#define lib_storage_file_platform_open(path, writable, file) lib_storage_test_open_stream(path, (writable) ? "rb+" : "rb", file)
#define lib_storage_file_platform_writer_open(path, append, file) lib_storage_test_open_stream(path, (append) ? "ab" : "wb", file)
#define lib_storage_file_platform_seek lib_storage_test_seek_stream
#define lib_storage_file_platform_tell(file) lib_storage_test_memory_tell((file)->stream)
#undef lib_c_fclose
#undef lib_c_fread
#undef lib_c_fwrite
#undef lib_c_ferror
#undef lib_c_fflush
#define lib_c_fclose lib_storage_test_close_stream
#define lib_c_fread(bytes, size, count, stream) (lib_storage_test_reject_read ? 0u : lib_storage_test_memory_read(bytes, size, count, stream))
#define lib_c_fwrite lib_storage_test_write_stream
#define lib_c_ferror(stream) lib_storage_test_stream_error
#define lib_c_fflush(stream) ((void)(stream), ++lib_storage_test_flush_calls, lib_storage_test_reject_flush ? LIB_C_EOF : 0)

#endif
