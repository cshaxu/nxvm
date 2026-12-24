#include "lib/types/test_interface.h"
#include "lib/base/process_interface.h"
#include "lib/types/text_interface.h"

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
    char image[7] = "x";
    lib_test_assert(!lib_base_process_resolve(image, 6u, "A:\\b\\c"));
    lib_test_assert(lib_text_compare(image, "x") == 0);
    lib_test_assert(!lib_base_process_resolve(image, sizeof(image), "plain"));
    lib_test_assert(lib_base_process_resolve(image, sizeof(image), "A:\\b\\c"));
    lib_test_assert(lib_text_compare(image, "A:\\b\\x") == 0);
    lib_test_assert(lib_base_process_resolve(image, sizeof(image), "D:/other"));
    lib_test_assert(lib_base_process_adjacent(directory, sizeof(directory), "data") == LIB_STATUS_OK);
    lib_test_assert(lib_text_compare(directory + lib_text_length(directory) - 4u, "data") == 0);
    char oversized[sizeof(directory)];
    for (lib_size i = 0; i < sizeof(oversized); ++i) oversized[i] = 'a';
    oversized[sizeof(oversized) - 1u] = 0;
    lib_test_assert(lib_base_process_adjacent(directory, sizeof(directory), oversized) ==
        LIB_STATUS_LIMIT_EXCEEDED);
    return 0;
}
