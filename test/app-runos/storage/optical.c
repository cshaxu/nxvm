#include "storage/optical_interface.h"
#include "lib/types/test_interface.h"
#include "lib/types/win32/file_interface.h"
#include "lib/types/memory_interface.h"

/* An ordinary file stands in for validated sectors. Its short tail
 * makes a speculative transfer fail before the requested sector does. */
void check_optical_window(void)
{
    HANDLE file = lib_win32_create_file_a("optical-window.tmp",
        LIB_WIN32_GENERIC_READ | LIB_WIN32_GENERIC_WRITE, 0, LIB_NULL,
        CREATE_NEW, FILE_FLAG_DELETE_ON_CLOSE, LIB_NULL);
    lib_test_assert(file != LIB_WIN32_INVALID_HANDLE_VALUE);
    lib_u8 block[X86_CD_SECTOR];
    for (unsigned i = 0; i < 300; ++i) {
        DWORD written;
        lib_memory_set(block, (int)i, sizeof(block));
        lib_test_assert(WriteFile(file, block, sizeof(block), &written, LIB_NULL));
        lib_test_assert(written == sizeof(block));
    }
    runos_optical drive = {.handle = file, .sectors = 600, .counted = LIB_TRUE};
    x86_optical source = runos_optical_source(&drive);
    lib_test_assert(source.read(&drive, 0, 1, block) && block[0] == 0);
    lib_test_assert(source.read(&drive, 1, 1, block) && block[0] == 1);
    lib_test_assert(drive.end > 2);
    lib_test_assert(source.read(&drive, 2, 1, block) && block[0] == 2);
    lib_test_assert(source.read(&drive, 298, 1, block) && block[0] == 42);
    lib_test_assert(source.read(&drive, 299, 1, block) && block[0] == 43);
    lib_test_assert(!source.read(&drive, 300, 1, block));
    /* The file does not support a media probe. Losing the device
     * must release both the active handle and any prefetched data. */
    drive.letter = 'D';
    lib_bool changed;
    lib_test_assert(!source.probe(&drive, &changed) && changed);
    lib_test_assert(!drive.handle && !drive.window);
}
