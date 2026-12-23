#include "lib/types/test_interface.h"
#include "lib/types/file_interface.h"
#include "lib/storage/file.h"

static lib_u32 operation, fail_at;
static lib_i64 position, length;
static lib_status seek_position(const lib_storage_file *file, lib_i64 offset, lib_i32 origin)
{
    (void)file;
    if (++operation == fail_at) return LIB_STATUS_IO_ERROR;
    position = origin == LIB_SEEK_END ? length + offset : offset;
    return LIB_STATUS_OK;
}
static lib_i64 tell_position(const lib_storage_file *file)
{
    (void)file;
    return ++operation == fail_at ? -1 : position;
}
static lib_status open_position(const char *path, lib_bool readwrite, lib_storage_file *file)
{
    (void)path;
    (void)readwrite;
    (void)file;
    position = 0;
    return LIB_STATUS_OK;
}
#define storage_file_platform_open open_position
#define storage_file_platform_seek seek_position
#define storage_file_platform_tell tell_position
#include "lib/storage/file.c"

int main(void)
{
    lib_storage_file file = { 0 };
    for (fail_at = 0; fail_at <= 3; ++fail_at) {
        lib_size count = 99;
        operation = 0;
        length = 23;
        lib_status status = lib_storage_file_open_sized("probe", LIB_FALSE, 23, &file, &count);
        lib_test_assert(status == (fail_at ? LIB_STATUS_IO_ERROR : LIB_STATUS_OK));
        lib_test_assert(operation == (fail_at ? fail_at : 3));
        lib_test_assert(count == (fail_at ? 99u : 23u));
        if (!fail_at) lib_test_assert(position == 0);
    }
    /* The limit is checked before narrowing to the host size. */
    lib_size count = 99;
    length = (lib_i64)0x100000000ULL + 7;
    fail_at = 0;
    lib_test_assert(lib_storage_file_open_sized("probe", LIB_FALSE, 23, &file, &count)
        == LIB_STATUS_LIMIT_EXCEEDED);
    lib_test_assert(count == 99 && position == 0);
    return 0;
}
