#include "lib/types/test_interface.h"
#include "lib/types/file_interface.h"
#ifndef LIB_STORAGE_TEST_CLEANUP_H
#define LIB_STORAGE_TEST_CLEANUP_H

/* Windows may retain a just-closed image briefly while an external filter
 * observes it.  Tests call this only after their machine/runtime has been
 * destroyed: a persistent file handle still fails after the bounded wait. */

#include "lib/base/sync_interface.h"

static lib_i32 lib_storage_test_cleanup_file(const char *path)
{
    for (lib_u32 attempt = 0u; attempt < 100u; ++attempt) {
        if (lib_c_remove(path) == 0) return 1;
        lib_base_sync_sleep_milliseconds(10u);
    }
    return 0;
}

#endif
