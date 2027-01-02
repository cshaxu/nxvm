#define _POSIX_C_SOURCE 200809L
#include "../memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/test_interface.h"
#include "lib/types/os_file_interface.h"

static lib_c_file *lib_storage_linux_test_open(const char *path, const char *mode)
{
    lib_test_assert(!lib_text_compare(path, "storage-\xe6\xb5\x8b-\xf0\x9f\x8e\xb5.bin"));
    return lib_storage_test_memory_open(mode);
}

#undef lib_c_fopen
#undef lib_c_fclose
#undef lib_linux_flock
#undef lib_linux_fseeko
#undef lib_linux_ftello
#define lib_c_fopen lib_storage_linux_test_open
#define lib_c_fclose lib_storage_test_memory_close
#define lib_linux_flock(fd, flags) 0
#define lib_linux_fseeko lib_storage_test_memory_seek
#define lib_linux_ftello lib_storage_test_memory_tell
#include "lib/storage/linux/file.c"
