#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/base/process_interface.h"
#include "lib/types/os_process_interface.h"
#include "lib/types/os_text_interface.h"
#include "lib/types/os_file_interface.h"
#include "lib/types/os_window_interface.h"

/* Pin the file while loading and reject reparse points and redirection. */
lib_status lib_base_process_module(const char *path, const char *symbol,
    lib_base_process_entry *out_entry, lib_u32 *out_error)
{
    lib_win32_wchar wide[32768], actual[32768];
    if (!lib_win32_multi_byte_to_wide_char(LIB_WIN32_CP_UTF8,
        LIB_WIN32_MB_ERR_INVALID_CHARS, path, -1, wide, 32768)) {
        *out_error = lib_win32_get_last_error();
        return LIB_STATUS_IO_ERROR;
    }
    lib_win32_handle file = lib_win32_create_file_w(wide, LIB_WIN32_GENERIC_READ,
        LIB_WIN32_FILE_SHARE_READ, LIB_NULL, LIB_WIN32_OPEN_EXISTING,
        LIB_WIN32_FILE_FLAG_OPEN_REPARSE_POINT, LIB_NULL);
    if (file == LIB_WIN32_INVALID_HANDLE_VALUE) {
        *out_error = lib_win32_get_last_error();
        return LIB_STATUS_IO_ERROR;
    }
    lib_win32_hinstance module = LIB_NULL;
    lib_win32_file_information info;
    if (!lib_win32_get_file_information_by_handle(file, &info))
        *out_error = lib_win32_get_last_error();
    else if (info.dwFileAttributes & LIB_WIN32_FILE_ATTRIBUTE_REPARSE_POINT)
        *out_error = LIB_WIN32_ERROR_ACCESS_DENIED;
    else {
        module = lib_win32_load_library_ex_w(wide, LIB_NULL,
            LIB_WIN32_LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LIB_WIN32_LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (!module) *out_error = lib_win32_get_last_error();
    }
    lib_win32_close_handle(file);
    if (!module)
        return *out_error == LIB_WIN32_ERROR_BAD_EXE_FORMAT ? LIB_STATUS_UNSUPPORTED : LIB_STATUS_IO_ERROR;
    const lib_win32_dword length = lib_win32_get_module_file_name_w(module, actual, 32768);
    if (!length || length >= 32768 ||
        lib_win32_compare_string_ordinal(wide, -1, actual, -1, LIB_WIN32_TRUE) != LIB_WIN32_CSTR_EQUAL) {
        *out_error = LIB_WIN32_ERROR_ACCESS_DENIED;
        return LIB_STATUS_IO_ERROR;
    }
    lib_win32_farproc entry = lib_win32_get_proc_address(module, symbol);
    lib_memory_copy(out_entry, &entry, sizeof(entry));
    return LIB_STATUS_OK;
}
