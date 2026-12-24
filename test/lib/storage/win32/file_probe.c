#include "../file_probe_interface.h"
#include "lib/types/os_scalar_interface.h"
#include "lib/types/os_file_interface.h"
#include "lib/types/os_text_interface.h"
#include "lib/types/test_interface.h"

static const lib_win32_wchar *lib_storage_win32_test_wide_path(const char *path)
{
    static _Thread_local lib_win32_wchar wide[260];
    lib_test_assert(lib_win32_multi_byte_to_wide_char(LIB_WIN32_CP_UTF8,
        LIB_WIN32_MB_ERR_INVALID_CHARS, path, -1, wide, 260) > 0);
    return wide;
}

lib_c_file *lib_storage_test_open_binary(const char *path)
{ return lib_win32_wfopen(lib_storage_win32_test_wide_path(path), L"rb"); }

lib_bool lib_storage_test_remove_file(const char *path)
{ return lib_win32_wremove(lib_storage_win32_test_wide_path(path)) == 0; }
