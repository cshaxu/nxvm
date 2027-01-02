#include "../memory_interface.h"
#include "lib/types/os_scalar_interface.h"
#include "lib/types/os_file_interface.h"
#include "lib/types/os_text_interface.h"
#include "lib/types/test_interface.h"

/* Validate the name independently on both native entry points. */
static void lib_storage_win32_test_name(const lib_win32_wchar *path)
{
    const lib_win32_wchar *expected = L"storage-\u6d4b-\U0001f3b5.bin";
    for (lib_size i = 0; ; ++i) {
        lib_test_assert(path[i] == expected[i]);
        if (!expected[i]) break;
    }
}

static lib_c_file *lib_storage_win32_test_writer(const lib_win32_wchar *path, const lib_win32_wchar *mode)
{
    lib_storage_win32_test_name(path);
    lib_test_assert((mode[0] == L'w' || mode[0] == L'a') && mode[1] == L'b' && !mode[2]);
    return lib_storage_test_memory_open(mode[0] == L'w' ? "wb" : "ab");
}

#undef lib_win32_create_file_w
#undef lib_win32_open_osfhandle
#undef lib_win32_fdopen
#undef lib_win32_close_handle
#undef lib_win32_close
#undef lib_win32_wfopen
#undef lib_win32_fseeki64
#undef lib_win32_ftelli64
#define lib_win32_create_file_w(path, access, share, security, disposition, flags, template_file) \
    ((void)(access), (void)(share), lib_storage_win32_test_name(path), (lib_win32_handle)(lib_uptr)7u)
#define lib_win32_open_osfhandle(handle, flags) 8
#define lib_win32_fdopen(fd, mode) lib_storage_test_memory_open(mode)
#define lib_win32_close_handle(handle) ((void)0)
#define lib_win32_close(fd) ((void)0)
#define lib_win32_wfopen lib_storage_win32_test_writer
#define lib_win32_fseeki64 lib_storage_test_memory_seek
#define lib_win32_ftelli64 lib_storage_test_memory_tell
#include "lib/storage/win32/file.c"
