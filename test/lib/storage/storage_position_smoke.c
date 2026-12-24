#include "lib/types/test_interface.h"
#include "lib/types/file_interface.h"
#include "lib/storage/file.h"

static lib_u32 lib_storage_test_operation, lib_storage_test_fail_at;
static lib_i64 lib_storage_test_position, lib_storage_test_length;
static lib_status lib_storage_test_seek_position(const lib_storage_file *file, lib_i64 offset, lib_i32 origin)
{
    (void)file;
    if (++lib_storage_test_operation == lib_storage_test_fail_at) return LIB_STATUS_IO_ERROR;
    lib_storage_test_position = origin == LIB_SEEK_END ? lib_storage_test_length + offset : offset;
    return LIB_STATUS_OK;
}
static lib_i64 lib_storage_test_tell_position(const lib_storage_file *file)
{
    (void)file;
    return ++lib_storage_test_operation == lib_storage_test_fail_at ? -1 : lib_storage_test_position;
}
static lib_status lib_storage_test_open_position(const char *path, lib_bool readwrite, lib_storage_file *file)
{
    (void)path;
    (void)readwrite;
    (void)file;
    lib_storage_test_position = 0;
    return LIB_STATUS_OK;
}
#define lib_storage_file_platform_open lib_storage_test_open_position
#define lib_storage_file_platform_seek lib_storage_test_seek_position
#define lib_storage_file_platform_tell lib_storage_test_tell_position
#include "lib/storage/file.c"

int main(void)
{
    lib_storage_file file = { 0 };
    for (lib_storage_test_fail_at = 0; lib_storage_test_fail_at <= 3; ++lib_storage_test_fail_at) {
        lib_size count = 99;
        lib_storage_test_operation = 0;
        lib_storage_test_length = 23;
        lib_status status = lib_storage_file_open_sized("probe", LIB_FALSE, 23, &file, &count);
        lib_test_assert(status == (lib_storage_test_fail_at ? LIB_STATUS_IO_ERROR : LIB_STATUS_OK));
        lib_test_assert(lib_storage_test_operation == (lib_storage_test_fail_at ? lib_storage_test_fail_at : 3));
        lib_test_assert(count == (lib_storage_test_fail_at ? 99u : 23u));
        if (!lib_storage_test_fail_at) lib_test_assert(lib_storage_test_position == 0);
    }
    /* The limit is checked before narrowing to the host size. */
    lib_size count = 99;
    lib_storage_test_length = (lib_i64)0x100000000ULL + 7;
    lib_storage_test_fail_at = 0;
    lib_test_assert(lib_storage_file_open_sized("probe", LIB_FALSE, 23, &file, &count)
        == LIB_STATUS_LIMIT_EXCEEDED);
    lib_test_assert(count == 99 && lib_storage_test_position == 0);
    return 0;
}
