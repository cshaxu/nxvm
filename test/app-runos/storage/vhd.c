#include "storage/vhd_interface.h"
#include "lib/types/test_interface.h"

#ifdef RUNOS_STORAGE_FAULTS
#include "lib/types/file_interface.h"

static enum { NONE, WRITE_FAILURE, FLUSH_FAILURE, CLOSE_FAILURE } fault;

lib_size __real_fwrite(const void *, lib_size, lib_size, lib_c_file *);
int __real_fflush(lib_c_file *);
int __real_fclose(lib_c_file *);

lib_size __wrap_fwrite(const void *data, lib_size size, lib_size count, lib_c_file *stream)
{
    if (fault != WRITE_FAILURE) return __real_fwrite(data, size, count, stream);
    fault = NONE;
    return 0u;
}

int __wrap_fflush(lib_c_file *stream)
{
    if (fault != FLUSH_FAILURE) return __real_fflush(stream);
    fault = NONE;
    return LIB_C_EOF;
}

int __wrap_fclose(lib_c_file *stream)
{
    /* The real close must release the lease even when reporting failure. */
    int result = __real_fclose(stream);
    if (fault != CLOSE_FAILURE) return result;
    fault = NONE;
    return LIB_C_EOF;
}

static void check_storage_faults(const char *file)
{
    runos_vhd disk = {0};
    lib_u8 sector[RUNOS_VHD_SECTOR_BYTES] = {0};
    lib_test_assert(runos_vhd_open(file, LIB_STORAGE_MEDIUM_DIRECT, &disk) == LIB_STATUS_OK);
    fault = WRITE_FAILURE;
    lib_test_assert(runos_vhd_write(&disk, 0u, sector) == LIB_STATUS_IO_ERROR);
    lib_test_assert(fault == NONE);
    /* A failed flush may still persist on close. Rewrite an unchanged sector. */
    fault = FLUSH_FAILURE;
    lib_test_assert(runos_vhd_write(&disk, 1u, sector) == LIB_STATUS_IO_ERROR);
    lib_test_assert(fault == NONE);
    fault = CLOSE_FAILURE;
    lib_test_assert(runos_vhd_close(&disk) == LIB_STATUS_IO_ERROR);
    lib_test_assert(fault == NONE && !disk.medium && disk.sectors == 0u);
    lib_test_assert(runos_vhd_open(file, LIB_STORAGE_MEDIUM_DIRECT, &disk) == LIB_STATUS_OK);
    lib_test_assert(runos_vhd_close(&disk) == LIB_STATUS_OK);
}
#endif

int main(int argc, char **argv)
{
    lib_test_assert(argc == 2);
    const char *file = argv[1];
    lib_u32 sectors;
    lib_bool signed_sector;
    lib_test_assert(runos_vhd_probe(file, &sectors, &signed_sector) == LIB_STATUS_OK &&
        sectors == 10080u && !signed_sector);
    runos_vhd disk = {0}, peer = {0};
    lib_u8 data[512] = {0};
    lib_test_assert(runos_vhd_open(file, LIB_STORAGE_MEDIUM_DIRECT, &disk) == LIB_STATUS_OK);
    lib_test_assert(disk.sectors == 10080u);
    lib_test_assert(runos_vhd_open(file, LIB_STORAGE_MEDIUM_DIRECT, &peer) != LIB_STATUS_OK && !peer.medium);
    data[0] = data[510] = 0x55u;
    data[511] = 0xaau;
    lib_test_assert(runos_vhd_write(&disk, 0, data) == LIB_STATUS_OK);
    data[510] = 0;
    lib_test_assert(runos_vhd_write(&disk, disk.sectors - 1, data) == LIB_STATUS_OK);
    lib_test_assert(runos_vhd_write(&disk, disk.sectors, data) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(runos_vhd_read(&disk, 0xffffffffu, data) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(runos_vhd_close(&disk) == LIB_STATUS_OK && !disk.medium);
    lib_test_assert(runos_vhd_probe(file, &sectors, &signed_sector) == LIB_STATUS_OK && signed_sector);
    lib_test_assert(runos_vhd_open(file, LIB_STORAGE_MEDIUM_OVERLAY, &disk) == LIB_STATUS_OK);
    lib_test_assert(runos_vhd_read(&disk, 0u, data) == LIB_STATUS_OK && data[0] == 0x55u);
    lib_test_assert(runos_vhd_read(&disk, 1u, data) == LIB_STATUS_OK && data[0] == 0u);
    data[0] = 0x42u;
    lib_test_assert(runos_vhd_write(&disk, 0u, data) == LIB_STATUS_OK);
    lib_test_assert(runos_vhd_open(file, LIB_STORAGE_MEDIUM_OVERLAY, &peer) == LIB_STATUS_OK);
    lib_test_assert(runos_vhd_read(&peer, 0u, data) == LIB_STATUS_OK && data[0] == 0x55u);
    lib_test_assert(runos_vhd_read(&disk, 0u, data) == LIB_STATUS_OK && data[0] == 0x42u);
    lib_test_assert(runos_vhd_close(&peer) == LIB_STATUS_OK);
    lib_test_assert(runos_vhd_close(&disk) == LIB_STATUS_OK);

    lib_test_assert(runos_vhd_open(file, LIB_STORAGE_MEDIUM_DIRECT, &peer) == LIB_STATUS_OK);
    lib_test_assert(runos_vhd_read(&peer, 0, data) == LIB_STATUS_OK);
    lib_test_assert(data[0] == 0x55u && data[511] == 0xaau);
    lib_test_assert(runos_vhd_read(&peer, peer.sectors - 1, data) == LIB_STATUS_OK);
    lib_test_assert(data[511] == 0xaau);
    lib_test_assert(runos_vhd_close(&peer) == LIB_STATUS_OK);
#ifdef RUNOS_STORAGE_FAULTS
    check_storage_faults(file);
#endif
    return 0;
}
