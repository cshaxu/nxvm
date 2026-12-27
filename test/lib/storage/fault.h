#ifndef LIB_STORAGE_TEST_FAULT_H
#define LIB_STORAGE_TEST_FAULT_H

#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"
#include "lib/types/file_interface.h"
#include "lib/storage/file_interface.h"
#include "cleanup.h"

static lib_u32 lib_storage_test_allocations, lib_storage_test_live_allocations;
static lib_u32 lib_storage_test_allocation_attempts, lib_storage_test_fail_allocation_at;
static lib_size lib_storage_test_last_allocation;
static lib_bool lib_storage_test_reject_allocation;
static void *lib_storage_test_allocate_bytes(lib_size count)
{
    ++lib_storage_test_allocation_attempts;
    lib_storage_test_last_allocation = count;
    void *bytes = lib_storage_test_reject_allocation || lib_storage_test_allocation_attempts == lib_storage_test_fail_allocation_at ? LIB_NULL : lib_allocate(count);
    if (bytes != LIB_NULL) { ++lib_storage_test_allocations; ++lib_storage_test_live_allocations; }
    return bytes;
}
static inline void *lib_storage_test_allocate_zero(lib_size count, lib_size size)
{
    lib_test_assert(size == 0u || count <= (lib_size)-1 / size);
    void *bytes = lib_storage_test_allocate_bytes(count * size);
    if (bytes != LIB_NULL) lib_memory_set(bytes, 0, count * size);
    return bytes;
}
static void lib_storage_test_release_bytes(void *bytes)
{
    if (bytes != LIB_NULL) { lib_test_assert(lib_storage_test_live_allocations != 0u); --lib_storage_test_live_allocations; }
    lib_release(bytes);
}
#undef lib_allocate
#undef lib_allocate_zero
#undef lib_release
#define lib_allocate lib_storage_test_allocate_bytes
#define lib_allocate_zero lib_storage_test_allocate_zero
#define lib_release lib_storage_test_release_bytes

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
