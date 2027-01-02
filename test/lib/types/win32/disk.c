#include "lib/types/file_interface.h"
#include "lib/types/os_scalar_interface.h"
#include "lib/types/process_interface.h"
#include "lib/types/scalar_interface.h"

/* A linked but unused Storage writer must never reach the host CRT. */
static lib_c_file *lib_types_win32_test_deny_open(const lib_win32_wchar *path,
    const lib_win32_wchar *mode)
{
    (void)path;
    (void)mode;
    lib_process_exit_immediate(1);
}

lib_c_file *(*const lib_types_win32_test_disk_open)(const lib_win32_wchar *,
    const lib_win32_wchar *) = lib_types_win32_test_deny_open;

static lib_c_file *lib_types_win32_test_deny_descriptor(lib_i32 descriptor, const char *mode)
{
    (void)descriptor;
    (void)mode;
    lib_process_exit_immediate(1);
}

lib_c_file *(*const lib_types_win32_test_disk_descriptor)(lib_i32, const char *) =
    lib_types_win32_test_deny_descriptor;
