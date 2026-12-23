#ifndef STORAGE_FAULT_H
#define STORAGE_FAULT_H

#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"
#include "lib/types/file_interface.h"
#include "lib/storage/file_interface.h"
#include "cleanup.h"

static lib_u32 allocations, live_allocations;
static lib_u32 allocation_attempts, fail_allocation_at;
static lib_size last_allocation;
static lib_bool reject_allocation;
static void *allocate_bytes(lib_size count)
{
    ++allocation_attempts;
    last_allocation = count;
    void *bytes = reject_allocation || allocation_attempts == fail_allocation_at ? LIB_NULL : lib_allocate(count);
    if (bytes != LIB_NULL) { ++allocations; ++live_allocations; }
    return bytes;
}
static inline void *allocate_zero(lib_size count, lib_size size)
{
    lib_test_assert(size == 0u || count <= (lib_size)-1 / size);
    void *bytes = allocate_bytes(count * size);
    if (bytes != LIB_NULL) lib_memory_set(bytes, 0, count * size);
    return bytes;
}
static void release_bytes(void *bytes)
{
    if (bytes != LIB_NULL) { lib_test_assert(live_allocations != 0u); --live_allocations; }
    lib_release(bytes);
}
#undef lib_allocate
#undef lib_allocate_zero
#undef lib_release
#define lib_allocate allocate_bytes
#define lib_allocate_zero allocate_zero
#define lib_release release_bytes

static lib_bool reject_close;
static lib_u32 close_calls;
static lib_i32 close_stream(lib_c_file *stream)
{
    lib_i32 result = lib_c_fclose(stream);
    ++close_calls;
    return reject_close ? LIB_C_EOF : result;
}
#undef lib_c_fclose
#define lib_c_fclose close_stream
static lib_bool reject_read;
static lib_size read_stream(void *bytes, lib_size size, lib_size count, lib_c_file *stream)
{ return reject_read ? 0u : lib_c_fread(bytes, size, count, stream); }
#undef lib_c_fread
#define lib_c_fread read_stream
static lib_u32 write_calls, flush_calls, fail_write_at;
static lib_bool reject_flush;
static lib_size write_stream(const void *bytes, lib_size size, lib_size count, lib_c_file *stream)
{
    if (++write_calls == fail_write_at) count /= 2u;
    return lib_c_fwrite(bytes, size, count, stream);
}
static lib_i32 flush_stream(lib_c_file *stream)
{
    ++flush_calls;
    return reject_flush ? LIB_C_EOF : lib_c_fflush(stream);
}
#undef lib_c_fwrite
#undef lib_c_fflush
#define lib_c_fwrite write_stream
#define lib_c_fflush flush_stream
#include "lib/storage/file.h"
static lib_u32 seek_calls;
static lib_bool reject_seek;
static lib_status seek_stream(const lib_storage_file *file, lib_i64 offset, lib_i32 origin)
{
    ++seek_calls;
    return reject_seek ? LIB_STATUS_IO_ERROR : storage_file_platform_seek(file, offset, origin);
}
#define storage_file_platform_seek seek_stream

#endif
