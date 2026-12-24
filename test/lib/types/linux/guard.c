#define _DEFAULT_SOURCE
#include "../guard_interface.h"
#include "lib/types/test_interface.h"
#include "lib/types/os_memory_interface.h"

lib_u8 *lib_types_test_guard_create(lib_size *out_size)
{
    lib_size page_bytes;
    lib_u8 *pages;
    long page_size = lib_linux_sysconf(LIB_LINUX_SC_PAGESIZE);
    lib_test_assert(page_size > 0);
    page_bytes = (lib_size)page_size;
    pages = lib_linux_mmap(LIB_NULL, page_bytes * 2u, LIB_LINUX_PROT_READ | LIB_LINUX_PROT_WRITE,
        LIB_LINUX_MAP_PRIVATE | LIB_LINUX_MAP_ANONYMOUS, -1, 0);
    lib_test_assert(pages != LIB_LINUX_MAP_FAILED);
    lib_test_assert(lib_linux_mprotect(pages + page_bytes, page_bytes, LIB_LINUX_PROT_NONE) == 0);
    *out_size = page_bytes;
    return pages;
}

void lib_types_test_guard_destroy(lib_u8 *pages, lib_size size)
{
    lib_test_assert(lib_linux_munmap(pages, size * 2u) == 0);
}
