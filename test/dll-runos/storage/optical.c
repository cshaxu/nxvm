#include "optical_window_interface.h"
#include "storage/optical_interface.h"
#include "lib/types/test_interface.h"
#include "lib/types/win32/file_interface.h"
#include "lib/types/memory_interface.h"

/* An ordinary file stands in for validated sectors. Its short tail
 * makes a speculative transfer fail before the requested sector does. */
void dll_runos_test_storage_check_optical_window(void)
{
    HANDLE file = lib_win32_create_file_a("optical-window.tmp",
        LIB_WIN32_GENERIC_READ | LIB_WIN32_GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, LIB_NULL,
        CREATE_NEW, FILE_FLAG_DELETE_ON_CLOSE, LIB_NULL);
    lib_test_assert(file != LIB_WIN32_INVALID_HANDLE_VALUE);
    lib_u8 block[IBMPC_HARDWARE_CHIPS_OPTICAL_CD_SECTOR];
    for (unsigned i = 0; i < 1100; ++i) {
        DWORD written;
        lib_memory_set(block, (int)i, sizeof(block));
        block[1] = (lib_u8)(i >> 8);
        lib_test_assert(WriteFile(file, block, sizeof(block), &written, LIB_NULL));
        lib_test_assert(written == sizeof(block));
    }
    dll_runos_storage_optical drive = {.handle = file, .sectors = 1600, .counted = LIB_TRUE};
    ibmpc_hardware_chips_optical_device source = dll_runos_storage_optical_source(&drive);
    lib_test_assert(source.read(&drive, 0, 1, block) && block[0] == 0);
    lib_test_assert(source.read(&drive, 1, 1, block) && block[0] == 1);
    lib_test_assert(drive.end > 2);
    lib_test_assert(source.read(&drive, 2, 1, block) && block[0] == 2);
    /* A non-media command must not leave a probe for the next read.
     * Nor can a probe displace an outstanding prefetch. */
    dll_runos_storage_optical_begin_probe(&drive);
    dll_runos_storage_optical_end_probe(&drive);
    for (unsigned i = 3; i < 1100; ++i) {
        lib_test_assert(source.read(&drive, i, 1, block));
        lib_test_assert(block[0] == (lib_u8)i && block[1] == (lib_u8)(i >> 8));
        if (i == 511) {
            lib_test_assert(!drive.end);
            dll_runos_storage_optical_begin_probe(&drive);
            dll_runos_storage_optical_end_probe(&drive);
        }
        if (i == 512) lib_test_assert(drive.end == 1024);
    }
    lib_test_assert(!source.read(&drive, 1100, 1, block));

    /* Seek away from the first pending read, then lose the device
     * with another in flight. Neither result may cross the boundary. */
    lib_u8 chunk[32 * IBMPC_HARDWARE_CHIPS_OPTICAL_CD_SECTOR];
    for (unsigned pass = 0; pass < 2; ++pass) {
        for (unsigned i = 0; i < 512; i += 32) {
            lib_test_assert(source.read(&drive, i, 32, chunk));
            lib_test_assert(chunk[0] == (lib_u8)i && chunk[sizeof(chunk) - 1] == (lib_u8)(i + 31));
        }
        lib_test_assert(!drive.end);
    }
    /* The file does not support a media probe. Losing the device
     * must release both the active handle and any prefetched data. */
    dll_runos_storage_optical_begin_probe(&drive);
    drive.letter = 'D';
    lib_bool changed;
    lib_test_assert(!source.probe(&drive, &changed) && changed);
    lib_test_assert(!drive.handle && !drive.window);
}
