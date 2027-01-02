#include "../memory_interface.h"
#include "lib/types/test_interface.h"
#include "lib/types/file_interface.h"
/* Controlled Linux platform calls; executes the real file implementation. */
#include "lib/types/scalar_interface.h"

#define LIB_TYPES_LINUX_FILE_H
typedef lib_i64 lib_linux_off_t;
#define LIB_LINUX_LOCK_SH 1
#define LIB_LINUX_LOCK_EX 2
#define LIB_LINUX_LOCK_NB 4
#define lib_linux_fseeko lib_storage_test_memory_seek
#define lib_linux_ftello lib_storage_test_memory_tell
static lib_bool lib_storage_linux_test_reject_lock, lib_storage_linux_test_reject_open;
static lib_i32 lib_storage_linux_test_expected_lock;
static lib_u32 lib_storage_linux_test_closes;
static lib_c_file *lib_storage_linux_test_open_stream(const char *path, const char *mode)
{
    lib_test_assert(path != LIB_NULL);
    lib_test_assert(mode[0] == 'r' && mode[1] == 'b');
    lib_test_assert(mode[2] == (lib_storage_linux_test_expected_lock == LIB_LINUX_LOCK_EX ? '+' : '\0'));
    return lib_storage_linux_test_reject_open ? LIB_NULL : lib_storage_test_memory_open(mode);
}
static lib_i32 lib_storage_linux_test_close_stream(lib_c_file *stream)
{
    ++lib_storage_linux_test_closes;
    return lib_storage_test_memory_close(stream);
}
static lib_i32 lib_storage_linux_test_descriptor(lib_c_file *stream) { lib_test_assert(stream != LIB_NULL); return 7; }
static lib_i32 lib_storage_linux_test_lock_stream(lib_i32 fd, lib_i32 operation)
{
    lib_test_assert(fd == 7 && operation == (lib_storage_linux_test_expected_lock | LIB_LINUX_LOCK_NB));
    return lib_storage_linux_test_reject_lock ? -1 : 0;
}
#undef lib_c_fopen
#undef lib_c_fclose
#define lib_c_fopen lib_storage_linux_test_open_stream
#define lib_c_fclose lib_storage_linux_test_close_stream
#define lib_linux_fileno lib_storage_linux_test_descriptor
#define lib_linux_flock lib_storage_linux_test_lock_stream
#include "lib/storage/linux/file.c"

/* A denied lock closes only its own description. Existing readers remain usable. */
static void lib_storage_linux_test_lock_lifetime(void)
{
    lib_storage_file first = { 0 }, second = { 0 }, denied = { 0 };
    lib_u8 byte = 42u, result;
    lib_storage_test_memory_init(&byte, 1u, 1u);
    lib_storage_linux_test_expected_lock = LIB_LINUX_LOCK_SH;
    lib_storage_linux_test_reject_lock = LIB_FALSE;
    lib_test_assert(lib_storage_file_platform_open("fixture", LIB_FALSE, &first) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_file_platform_open("alias", LIB_FALSE, &second) == LIB_STATUS_OK);
    lib_test_assert(first.stream != second.stream);
    lib_storage_linux_test_expected_lock = LIB_LINUX_LOCK_EX;
    lib_storage_linux_test_reject_lock = LIB_TRUE;
    lib_test_assert(lib_storage_file_platform_open("alias", LIB_TRUE, &denied) == LIB_STATUS_IO_ERROR);
    lib_test_assert(!denied.stream && lib_storage_file_read_exact(&first, 1u, &result) == LIB_STATUS_OK && result == byte);
    lib_test_assert(lib_storage_file_close(&first) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_file_platform_open("fixture", LIB_TRUE, &denied) == LIB_STATUS_IO_ERROR);
    lib_test_assert(!denied.stream && lib_storage_file_read_exact(&second, 1u, &result) == LIB_STATUS_OK && result == byte);
    lib_test_assert(lib_storage_file_close(&second) == LIB_STATUS_OK);
    lib_storage_linux_test_reject_lock = LIB_FALSE;
    lib_test_assert(lib_storage_file_platform_open("alias", LIB_TRUE, &first) == LIB_STATUS_OK);
    lib_test_assert(lib_storage_file_close(&first) == LIB_STATUS_OK);
}

int main(void)
{
    lib_u8 bytes[4097];
    lib_storage_test_memory_init(bytes, sizeof(bytes), 0u);
    lib_storage_file invalid = { 0 };
    lib_test_assert(lib_storage_file_platform_open("\xed\xa0\x80", LIB_FALSE, &invalid) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(lib_storage_file_platform_writer_open("\xc0\xaf", LIB_FALSE, &invalid) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(invalid.stream == LIB_NULL && lib_storage_linux_test_closes == 0u);
    for (lib_i32 write = 0; write != 2; ++write) {
        for (lib_u32 failure = 0u; failure != 2u; ++failure) {
            lib_storage_linux_test_reject_lock = failure != 0u;
            lib_storage_file file = { 0 };
            lib_u32 before = lib_storage_linux_test_closes;
            lib_storage_linux_test_expected_lock = write ? LIB_LINUX_LOCK_EX : LIB_LINUX_LOCK_SH;
            lib_status status = lib_storage_file_platform_open("fixture", write, &file);
            lib_test_assert(status == (lib_storage_linux_test_reject_lock ? LIB_STATUS_IO_ERROR : LIB_STATUS_OK));
            lib_test_assert((file.stream == LIB_NULL) == (lib_storage_linux_test_reject_lock != 0));
            if (!lib_storage_linux_test_reject_lock && write) {
                lib_test_assert(lib_storage_file_platform_tell(&file) == 0);
                lib_test_assert(lib_storage_file_write_exact(&file, "abc", 3u, LIB_NULL) == LIB_STATUS_OK);
                lib_test_assert(lib_storage_file_platform_seek(&file, 1, LIB_SEEK_SET) == LIB_STATUS_OK);
                lib_test_assert(lib_storage_file_platform_tell(&file) == 1);
                lib_test_assert(lib_storage_file_platform_seek(&file, 0, LIB_SEEK_END) == LIB_STATUS_OK);
                lib_test_assert(lib_storage_file_platform_tell(&file) == 3);
                lib_test_assert(lib_storage_file_platform_seek(&file, 4096, LIB_SEEK_SET) == LIB_STATUS_OK);
                lib_test_assert(lib_storage_file_write_exact(&file, "Z", 1u, LIB_NULL) == LIB_STATUS_OK);
                lib_test_assert(lib_storage_file_platform_seek(&file, 7, LIB_SEEK_SET) == LIB_STATUS_OK);
                lib_test_assert(lib_storage_file_platform_tell(&file) == 7);
                lib_test_assert(lib_storage_file_platform_seek(&file, 0, LIB_SEEK_END) == LIB_STATUS_OK);
                lib_test_assert(lib_storage_file_platform_tell(&file) == 4097);
                lib_test_assert(bytes[2] == 'c' && bytes[4096] == 'Z');
            }
            lib_test_assert(lib_storage_file_close(&file) == LIB_STATUS_OK);
            lib_u32 native_closes = before + failure;
            lib_test_assert(lib_storage_linux_test_closes == native_closes && file.stream == LIB_NULL);
            lib_storage_linux_test_reject_open = LIB_TRUE;
            lib_test_assert(lib_storage_file_platform_open("fixture", write, &file) == LIB_STATUS_IO_ERROR);
            lib_test_assert(file.stream == LIB_NULL && lib_storage_linux_test_closes == native_closes);
            lib_storage_linux_test_reject_open = LIB_FALSE;
        }
    }
    lib_storage_linux_test_lock_lifetime();
    return 0;
}
