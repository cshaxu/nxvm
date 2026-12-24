#include "../file_probe_interface.h"
#include "lib/types/test_interface.h"
#include "lib/types/os_file_interface.h"

void lib_storage_test_check_utf8_file(const char *path)
{
    (void)path;
    lib_c_file *native = lib_win32_wfopen(L"storage-\u6d4b-\U0001f3b5.bin", L"rb");
    lib_test_assert(native != LIB_NULL);
    lib_test_assert(lib_c_fclose(native) == 0);
    lib_test_assert(lib_win32_wremove(L"storage-\u6d4b-\U0001f3b5.bin") == 0);
}
