#ifndef IBMPC_MACHINE_TEST_MEDIA_FILE_FIXTURE_H
#define IBMPC_MACHINE_TEST_MEDIA_FILE_FIXTURE_H

#include "ibmpc-hardware/board-base/media_interface.h"
#include "lib/storage/file_interface.h"

/* Cross a page boundary and reject both smaller HDD fixture sizes. */
#define IBMPC_MACHINE_TEST_MEDIA_FDD_BYTES (12u * 512u)
static const ibmpc_hardware_board_base_media_geometry ibmpc_machine_test_media_fdd_geometry = {
    12u, 512u, 2u, 2u, 3u
};

static inline lib_bool ibmpc_machine_test_media_first_byte_matches(const char *path, lib_u8 expected)
{
    lib_storage_file_reader *reader = LIB_NULL;
    lib_u8 value;
    if (lib_storage_file_reader_open(path, &reader) != LIB_STATUS_OK) return LIB_FALSE;
    const lib_status status = lib_storage_file_reader_read(reader, 1u, &value);
    return lib_storage_file_reader_close(&reader) == LIB_STATUS_OK &&
        status == LIB_STATUS_OK && value == expected;
}

#endif
