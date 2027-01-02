#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/base/process_interface.h"
#include "lib/types/os_process_interface.h"
#include "lib/types/os_text_interface.h"
#include "lib/base/text_interface.h"

lib_bool lib_base_process_module_name(const char *name)
{
    const lib_size length = lib_text_length(name);
    return length > 4u && lib_base_text_ascii_equal(name + length - 4u, ".dll");
}

static lib_bool lib_base_win32_process_separator(char ch)
{
    return ch == '/' || ch == '\\';
}

static lib_bool lib_base_win32_process_root(const char *path, const char *separator)
{
    if (path[0] != path[1] || !lib_base_win32_process_separator(path[0]))
        return separator == path || (path[1] == ':' && separator == path + 2);

    /* UNC roots include server and share. Extended drives use ? and drive. */
    if (lib_text_compare_n(path, "\\\\?\\", 4u) == 0 &&
        (path[4] | 0x20) == 'u' && (path[5] | 0x20) == 'n' &&
        (path[6] | 0x20) == 'c' && path[7] == '\\')
        path += 8;
    else path += 2;
    lib_u32 parts = 0u;
    for (; path < separator; ++path)
        parts += lib_base_win32_process_separator(*path);
    return parts < 2u;
}

static lib_status lib_base_win32_process_directory(char *path, lib_i32 bytes)
{
    char *end = path + bytes - 1;
    while (end > path && !lib_base_win32_process_separator(end[-1])) --end;
    if (end == path) return LIB_STATUS_IO_ERROR;
    if (!lib_base_win32_process_root(path, end - 1)) --end;
    *end = '\0';
    return LIB_STATUS_OK;
}

lib_status lib_base_process_executable_directory(char *out_directory, lib_size capacity)
{
    lib_win32_dword length;
    lib_win32_wchar *path;
    lib_i32 bytes;
    lib_status status;

    if (out_directory == LIB_NULL || capacity < 2u || capacity > LIB_INT32_MAX) return LIB_STATUS_INVALID_ARGUMENT;
    path = lib_allocate(capacity * sizeof(*path));
    if (path == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    length = lib_win32_get_module_file_name_w(LIB_NULL, path, (lib_win32_dword)capacity);
    if (length == 0u) status = LIB_STATUS_IO_ERROR;
    else if (length >= capacity) status = LIB_STATUS_LIMIT_EXCEEDED;
    else {
        bytes = lib_win32_wide_char_to_multi_byte(LIB_WIN32_CP_UTF8,
            LIB_WIN32_WC_ERR_INVALID_CHARS, path, (lib_i32)length + 1, out_directory,
            (lib_i32)capacity, LIB_NULL, LIB_NULL);
        if (bytes > 0) status = lib_base_win32_process_directory(out_directory, bytes);
        else {
            bytes = lib_win32_wide_char_to_multi_byte(LIB_WIN32_CP_UTF8,
                LIB_WIN32_WC_ERR_INVALID_CHARS, path, -1, LIB_NULL, 0, LIB_NULL, LIB_NULL);
            if (bytes == 0) status = LIB_STATUS_UNSUPPORTED;
            else if ((lib_size)bytes > capacity) status = LIB_STATUS_LIMIT_EXCEEDED;
            else status = LIB_STATUS_IO_ERROR;
        }
    }
    lib_release(path);
    return status;
}
