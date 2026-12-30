#include "ibmpc-hardware/firmware/vbe/vbe_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/test_interface.h"

static lib_u8 dll_runos_test_firmware_checksum(const lib_u8 *data, lib_size bytes)
{
    lib_u8 sum = 0;
    for (lib_size i = 0; i < bytes; ++i) sum += data[i];
    return sum;
}

int dll_runos_test_addon_common_check_modes(void);

int main(int argc, char **argv)
{
    if (argc == 2 && !lib_text_compare(argv[1], "addon"))
        return dll_runos_test_addon_common_check_modes();
    lib_test_assert(ibmpc_hardware_firmware_vbe_rom[0] == 0x55 && ibmpc_hardware_firmware_vbe_rom[1] == 0xaa);
    lib_test_assert(ibmpc_hardware_firmware_vbe_rom[2] * 512u == sizeof(ibmpc_hardware_firmware_vbe_rom));
    lib_test_assert(!dll_runos_test_firmware_checksum(ibmpc_hardware_firmware_vbe_rom, sizeof(ibmpc_hardware_firmware_vbe_rom)));

    unsigned entries = 0;
    for (lib_size i = 0; i + 20u <= sizeof(ibmpc_hardware_firmware_vbe_rom); ++i) {
        const lib_u8 *info = ibmpc_hardware_firmware_vbe_rom + i;
        if (lib_memory_compare(info, "PMID", 4u)) continue;
        ++entries;
        lib_test_assert(!dll_runos_test_firmware_checksum(info, 20u));
    }
    lib_test_assert(entries == 1u);

    /* Validate the shipped descriptor, including its preferred timing. */
    static const lib_u8 header[] = {0,255,255,255,255,255,255,0};
    unsigned monitors = 0;
    for (lib_size i = 0; i + 128u <= sizeof(ibmpc_hardware_firmware_vbe_rom); ++i) {
        const lib_u8 *block = ibmpc_hardware_firmware_vbe_rom + i;
        if (lib_memory_compare(block, header, sizeof(header))) continue;
        ++monitors;
        lib_test_assert(block[18] == 1 && block[19] == 3 && block[126] == 0);
        lib_test_assert(!dll_runos_test_firmware_checksum(block, 128u));
        const lib_u8 *timing = block + 54;
        lib_test_assert((timing[0] | (timing[1] << 8)) == 10800);
        lib_test_assert((timing[2] | ((timing[4] & 0xf0) << 4)) == 1280);
        lib_test_assert((timing[5] | ((timing[7] & 0xf0) << 4)) == 1024);
    }
    lib_test_assert(monitors == 1);
    return 0;
}
