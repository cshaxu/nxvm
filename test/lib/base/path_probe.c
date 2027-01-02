#include "path_probe_interface.h"
#include "lib/base/process_interface.h"
#include "lib/types/test_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"

const char *lib_base_test_directory;
lib_size lib_base_test_queries;

static lib_status lib_base_test_host_directory(char *out_directory, lib_size capacity)
{
    ++lib_base_test_queries;
    if (!lib_base_test_directory) return LIB_STATUS_IO_ERROR;
    lib_size size = lib_text_length(lib_base_test_directory) + 1u;
    lib_test_assert(size <= capacity);
    lib_memory_copy(out_directory, lib_base_test_directory, size);
    return LIB_STATUS_OK;
}

#define lib_base_process_executable_directory lib_base_test_host_directory
#include "lib/base/process.c"
