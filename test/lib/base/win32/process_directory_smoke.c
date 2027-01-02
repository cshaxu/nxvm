#include "../process_directory_interface.h"

#include "lib/types/os_process_interface.h"
#include "lib/types/os_text_interface.h"
_Static_assert(sizeof(lib_win32_wchar) == 2u, "Windows path allocation uses two-byte units");
static lib_bool lib_base_win32_test_malformed_native;
static lib_win32_dword lib_base_win32_test_process_module_path(lib_win32_hinstance instance,
    lib_win32_wchar *output, lib_win32_dword capacity)
{
    lib_i32 count;
    (void)instance;
    if (lib_base_test_reject_path) return 0u;
    if (lib_base_win32_test_malformed_native) {
        lib_test_assert(capacity >= 2u);
        output[0] = 0xd800u; output[1] = 0u;
        return 1u;
    }
    count = lib_win32_multi_byte_to_wide_char(LIB_WIN32_CP_UTF8,
        LIB_WIN32_MB_ERR_INVALID_CHARS, lib_base_test_fixture_path, -1, LIB_NULL, 0);
    lib_test_assert(count > 0);
    if ((lib_win32_dword)count > capacity) return capacity;
    lib_test_assert(lib_win32_multi_byte_to_wide_char(LIB_WIN32_CP_UTF8,
        LIB_WIN32_MB_ERR_INVALID_CHARS, lib_base_test_fixture_path, -1, output, count) == count);
    return (lib_win32_dword)count - 1u;
}
#undef lib_win32_get_module_file_name_w
#define lib_win32_get_module_file_name_w lib_base_win32_test_process_module_path
#define lib_base_process_executable_directory lib_base_test_probe_directory
#include "lib/base/win32/process.c"
#undef lib_base_process_executable_directory

int main(void)
{
    lib_test_assert(lib_base_process_module_name("x.DLL"));
    lib_test_assert(!lib_base_process_module_name("x.so"));
    lib_test_assert(!lib_base_process_module_name(".dll"));
    char small[11] = {0};
    small[10] = '!';
    static const struct { const char *path; const char *directory; } cases[] = {
        {"\\demo.exe", "\\"}, {"\\\\?\\D:\\apps\\demo.exe", "\\\\?\\D:\\apps"},
        {"C:\\apps\\demo.exe", "C:\\apps"}, {"C:/apps/demo.exe", "C:/apps"},
        {"C:\\demo.exe", "C:\\"}, {"C:/demo.exe", "C:/"},
        {"\\\\server\\share\\demo.exe", "\\\\server\\share\\"},
        {"\\\\server\\share\\apps\\demo.exe", "\\\\server\\share\\apps"},
        {"//server/share/demo", "//server/share/"},
        {"\\\\?\\C:\\demo.exe", "\\\\?\\C:\\"},
        {"\\\\?\\UNC\\server\\share\\demo.exe", "\\\\?\\UNC\\server\\share\\"},
        {"\\\\?\\UNC\\server\\share\\apps\\demo.exe", "\\\\?\\UNC\\server\\share\\apps"},
        {"\\\\?\\uNc\\server\\share\\demo.exe", "\\\\?\\uNc\\server\\share\\"},
        {"C:\\\xe6\xb5\x8b\\\xf0\x9f\x8e\xb5.exe", "C:\\\xe6\xb5\x8b"}};
    for (lib_size i = 0u; i < sizeof(cases) / sizeof(cases[0]); ++i)
        lib_base_test_check_path(cases[i].path, cases[i].directory);
    lib_base_test_fixture_path = "demo.exe";
    lib_test_assert(lib_base_test_probe_directory(small, 10u) == LIB_STATUS_IO_ERROR);
    lib_test_assert(small[10] == '!');
    lib_base_win32_test_malformed_native = LIB_TRUE;
    lib_test_assert(lib_base_test_probe_directory(small, 10u) == LIB_STATUS_UNSUPPORTED);
    lib_test_assert(small[10] == '!');
    return 0;
}
