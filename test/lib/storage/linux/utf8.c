#include "../file_probe_interface.h"
#include "lib/types/test_interface.h"

void lib_storage_test_check_utf8_file(const char *path)
{
    lib_test_assert(lib_c_remove(path) == 0);
}
