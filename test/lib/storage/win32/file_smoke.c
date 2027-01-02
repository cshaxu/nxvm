#include "../memory_interface.h"
#include "lib/types/test_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/os_file_interface.h"
#include "lib/types/os_scalar_interface.h"
#include "lib/types/os_text_interface.h"

static lib_u32 lib_storage_win32_test_stage, lib_storage_win32_test_handle_closes, lib_storage_win32_test_descriptor_closes, lib_storage_win32_test_opens;
static lib_bool lib_storage_win32_test_writable;
static lib_win32_handle lib_storage_win32_test_open_file(const lib_win32_wchar *path, lib_win32_dword access,
    lib_win32_dword share, void *security, lib_win32_dword disposition,
    lib_win32_dword attributes, lib_win32_handle template_file)
{
    (void)security; (void)attributes; (void)template_file;
    ++lib_storage_win32_test_opens;
    lib_test_assert(path[0] == L'f' && disposition == LIB_WIN32_OPEN_EXISTING);
    lib_test_assert(access == (LIB_WIN32_GENERIC_READ | (lib_storage_win32_test_writable ? LIB_WIN32_GENERIC_WRITE : 0u)));
    lib_test_assert(share == (lib_storage_win32_test_writable ? 0u : LIB_WIN32_FILE_SHARE_READ));
    return lib_storage_win32_test_stage == 1u ? LIB_WIN32_INVALID_HANDLE_VALUE : (lib_win32_handle)(lib_uptr)7u;
}
static lib_i32 lib_storage_win32_test_open_descriptor(lib_iptr handle, lib_i32 flags)
{
    lib_test_assert(handle == 7 && flags == (LIB_WIN32_O_BINARY |
        (lib_storage_win32_test_writable ? LIB_WIN32_O_RDWR : LIB_WIN32_O_RDONLY)));
    return lib_storage_win32_test_stage == 2u ? -1 : 8;
}
static lib_c_file *lib_storage_win32_test_stream(lib_i32 fd, const char *mode)
{
    lib_test_assert(fd == 8 && lib_text_compare(mode, lib_storage_win32_test_writable ? "rb+" : "rb") == 0);
    return lib_storage_win32_test_stage == 3u ? LIB_NULL : lib_storage_test_memory_open(mode);
}
static lib_win32_bool lib_storage_win32_test_close_handle(lib_win32_handle handle)
{ lib_test_assert((lib_uptr)handle == 7u); ++lib_storage_win32_test_handle_closes; return 1; }
static lib_i32 lib_storage_win32_test_close_descriptor(lib_i32 fd)
{ lib_test_assert(fd == 8); ++lib_storage_win32_test_descriptor_closes; return 0; }
#undef lib_win32_wfopen
#undef lib_win32_fseeki64
#undef lib_win32_ftelli64
#define lib_win32_wfopen(path, mode) lib_storage_test_memory_open((mode)[0] == L'a' ? "ab" : "wb")
#define lib_win32_fseeki64 lib_storage_test_memory_seek
#define lib_win32_ftelli64 lib_storage_test_memory_tell
#undef lib_win32_create_file_w
#undef lib_win32_open_osfhandle
#undef lib_win32_fdopen
#undef lib_win32_close_handle
#undef lib_win32_close
#define lib_win32_create_file_w lib_storage_win32_test_open_file
#define lib_win32_open_osfhandle lib_storage_win32_test_open_descriptor
#define lib_win32_fdopen lib_storage_win32_test_stream
#define lib_win32_close_handle lib_storage_win32_test_close_handle
#define lib_win32_close lib_storage_win32_test_close_descriptor
#include "lib/storage/win32/file.c"

int main(void)
{
    lib_u8 bytes[4097];
    lib_storage_test_memory_init(bytes, sizeof(bytes), 0u);
    lib_storage_file file = { 0 };
    lib_test_assert(lib_storage_file_platform_open("\xed\xa0\x80", LIB_FALSE, &file) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(lib_storage_file_platform_writer_open("\xc0\xaf", LIB_FALSE, &file) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(lib_storage_win32_test_opens == 0u && file.stream == LIB_NULL);
    for (lib_u32 mode = 0u; mode < 2u; ++mode) {
        lib_storage_win32_test_writable = mode != 0u;
        for (lib_storage_win32_test_stage = 0u; lib_storage_win32_test_stage < 4u; ++lib_storage_win32_test_stage) {
            lib_storage_win32_test_handle_closes = lib_storage_win32_test_descriptor_closes = 0u;
            lib_test_assert(lib_storage_file_platform_open("fixture", lib_storage_win32_test_writable, &file) ==
                (lib_storage_win32_test_stage ? LIB_STATUS_IO_ERROR : LIB_STATUS_OK));
            lib_test_assert((file.stream == LIB_NULL) == (lib_storage_win32_test_stage != 0u));
            lib_test_assert(lib_storage_win32_test_handle_closes == (lib_storage_win32_test_stage == 2u ? 1u : 0u));
            lib_test_assert(lib_storage_win32_test_descriptor_closes == (lib_storage_win32_test_stage == 3u ? 1u : 0u));
            if (!lib_storage_win32_test_stage && lib_storage_win32_test_writable) {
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
            lib_test_assert(lib_storage_file_close(&file) == LIB_STATUS_OK && file.stream == LIB_NULL);
        }
    }
    return 0;
}
