#include "lib/types/test_interface.h"
#include "lib/base/process_interface.h"

int main(void)
{
    char directory[4096];
    char small[2] = {0};
    lib_test_assert(lib_base_process_executable_directory(directory, sizeof(directory)) == LIB_STATUS_OK);
    lib_test_assert(lib_base_process_executable_directory(LIB_NULL, sizeof(directory)) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(directory[0] != '\0');
    small[1] = '!';
    lib_test_assert(lib_base_process_executable_directory(small, 1u) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(small[1] == '!');
    return 0;
}
