#include "storage/vhd.h"
#include "lib/types/test.h"

int main(void)
{
    runos_vhd disk = {0}, peer = {0};
    lib_u8 data[512] = {0};
    lib_test_assert(runos_vhd_open("fixed.vhd", &disk) == LIB_STATUS_OK);
    lib_test_assert(disk.sectors == 10080u);
    lib_test_assert(runos_vhd_open("fixed.vhd", &peer) != LIB_STATUS_OK && !peer.medium);
    data[0] = 0x55u;
    lib_test_assert(runos_vhd_write(&disk, 0, data) == LIB_STATUS_OK);
    data[511] = 0xaau;
    lib_test_assert(runos_vhd_write(&disk, disk.sectors - 1, data) == LIB_STATUS_OK);
    lib_test_assert(runos_vhd_write(&disk, disk.sectors, data) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(runos_vhd_read(&disk, 0xffffffffu, data) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(runos_vhd_close(&disk) == LIB_STATUS_OK && !disk.medium);
    lib_test_assert(runos_vhd_open("fixed.vhd", &peer) == LIB_STATUS_OK);
    lib_test_assert(runos_vhd_read(&peer, 0, data) == LIB_STATUS_OK);
    lib_test_assert(data[0] == 0x55u && data[511] == 0);
    lib_test_assert(runos_vhd_read(&peer, peer.sectors - 1, data) == LIB_STATUS_OK);
    lib_test_assert(data[511] == 0xaau);
    lib_test_assert(runos_vhd_close(&peer) == LIB_STATUS_OK);
    return 0;
}
