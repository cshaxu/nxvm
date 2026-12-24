#include "../guard_interface.h"
#include "lib/types/test_interface.h"
#include "lib/types/os_memory_interface.h"

lib_u8 *lib_types_test_guard_create(lib_size *out_size)
{
    lib_size page_bytes;
    lib_u8 *pages;
    lib_win32_system_info info;
    lib_win32_dword old_protect;
    lib_win32_get_system_info(&info);
    page_bytes = info.dwPageSize;
    pages = lib_win32_virtual_alloc(LIB_NULL, page_bytes * 2u, LIB_WIN32_MEM_RESERVE | LIB_WIN32_MEM_COMMIT, LIB_WIN32_PAGE_READWRITE);
    lib_test_assert(pages != LIB_NULL);
    lib_test_assert(lib_win32_virtual_protect(pages + page_bytes, page_bytes, LIB_WIN32_PAGE_NOACCESS, &old_protect));
    *out_size = page_bytes;
    return pages;
}

void lib_types_test_guard_destroy(lib_u8 *pages, lib_size size)
{
    (void)size;
    lib_test_assert(lib_win32_virtual_free(pages, 0, LIB_WIN32_MEM_RELEASE));
}
