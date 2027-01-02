#include "../process_directory_interface.h"

/* Exercise the actual POSIX leaf even on a Windows build. */
#define LIB_TYPES_LINUX_PROCESS_H
typedef lib_iptr lib_linux_ssize_t;
#define LIB_LINUX_SSIZE_MAX LIB_INT32_MAX
static lib_linux_ssize_t lib_base_linux_test_process_readlink(const char *name, char *output, lib_size capacity)
{
    lib_size length = lib_text_length(lib_base_test_fixture_path);
    lib_test_assert(lib_text_compare(name, "/proc/self/exe") == 0);
    if (lib_base_test_reject_path) return -1;
    if (length > capacity) length = capacity;
    lib_memory_copy(output, lib_base_test_fixture_path, length);
    return (lib_linux_ssize_t)length;
}
#define lib_linux_readlink lib_base_linux_test_process_readlink
#define lib_base_process_executable_directory lib_base_test_probe_directory
#include "lib/base/linux/process.c"
#undef lib_base_process_executable_directory

int main(void)
{
    lib_test_assert(lib_base_process_module_name("x.so"));
    lib_test_assert(!lib_base_process_module_name("x.dll"));
    lib_test_assert(!lib_base_process_module_name(".so"));
    lib_test_assert(!lib_base_process_module_name("x.SO"));
    char directory[4096];
    char small[11] = {0};
    small[10] = '!';
    lib_base_test_check_path("/opt/demo", "/opt");
    lib_base_test_check_path("/demo", "/");
    lib_base_test_check_path("/opt/a\\b/demo", "/opt/a\\b");
    lib_base_test_check_path("/opt/a\\b", "/opt");
    lib_base_test_check_path("/opt/\xe6\xb5\x8b/\xf0\x9f\x8e\xb5", "/opt/\xe6\xb5\x8b");
    lib_base_test_fixture_path = "/opt/\xff/demo";
    lib_test_assert(lib_base_test_probe_directory(small, 10u) == LIB_STATUS_LIMIT_EXCEEDED);
    lib_test_assert(small[10] == '!');
    directory[sizeof(directory) - 1u] = '!';
    lib_test_assert(lib_base_test_probe_directory(directory, sizeof(directory) - 1u) == LIB_STATUS_UNSUPPORTED);
    lib_test_assert(directory[sizeof(directory) - 1u] == '!');
    return 0;
}
