#ifndef BASE_TEST_PROCESS_DIRECTORY_INTERFACE_H
#define BASE_TEST_PROCESS_DIRECTORY_INTERFACE_H

#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/test_interface.h"
#include "lib/base/process_interface.h"

static const char *fixture_path;
static lib_bool reject_path;

lib_status probe_directory(char *out_directory, lib_size capacity);

static void check_path(const char *path, const char *expected)
{
    char result[1024];
    lib_size length = lib_text_length(path);
    fixture_path = path;
    reject_path = LIB_FALSE;
    result[length + 1u] = '!';
    lib_test_assert(probe_directory(result, length + 1u) == LIB_STATUS_OK);
    lib_test_assert(result[length + 1u] == '!');
    lib_test_assert(lib_text_compare(result, expected) == 0);
    result[length] = '!';
    lib_test_assert(probe_directory(result, length) == LIB_STATUS_LIMIT_EXCEEDED);
    lib_test_assert(result[length] == '!');
    reject_path = LIB_TRUE;
    lib_test_assert(probe_directory(result, length) == LIB_STATUS_IO_ERROR);
    lib_test_assert(result[length] == '!');
    reject_path = LIB_FALSE;
}

#endif
