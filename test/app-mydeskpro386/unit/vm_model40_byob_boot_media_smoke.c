#include "x86-nxvm/machine/machine_interface.h"
#include "lib/types/types_interface.h"
#include "lib/types/file_interface.h"

#include "x86-nxvm/board-base/media_interface.h"
#include "x86-nxvm/machine/media/media_interface.h"
#include "../../x86-nxvm/machine/support/session_checks_interface.h"
#include "x86-nxvm/machine/media/fdd_interface.h"
#include "../support/model40_session_assets_interface.h"

#define MODEL40_FDD_BYTES (80u * 2u * 15u * 512u)

lib_i32 main(void)
{
    static lib_u8 even[MYDESKPRO386_ROM_CHIP_BYTES];
    static lib_u8 odd[MYDESKPRO386_ROM_CHIP_BYTES];
    static lib_u8 image[MODEL40_FDD_BYTES];
    lib_u8 cmos_seed[X86_NXVM_MACHINE_CMOS_SEED_BYTES];
    x86_nxvm_machine_config config = {0};
    x86_nxvm_machine_assets assets = {0};
    x86_nxvm_machine *session = LIB_NULL;
    x86_nxvm_board_media_info info;
    lib_i32 failed = 0;

    lib_memory_set(odd, 1, sizeof(odd));
    image[0] = 0xebu;
    image[1] = 0x3cu;
    image[510] = 0x55u;
    image[511] = 0xaau;
    config.bios_count = 2u;
    vm_model40_fixture_cmos_seed(cmos_seed);
    assets.bios[0u] = (x86_nxvm_machine_asset_bytes) { even, sizeof(even) };
    assets.bios[1u] = (x86_nxvm_machine_asset_bytes) { odd, sizeof(odd) };
    assets.cmos_seed = (x86_nxvm_machine_asset_bytes) { cmos_seed, sizeof(cmos_seed) };
    failed |= vm_model40_fixture_machine_create_from_assets(
        &config, &assets, &session) != LIB_STATUS_OK ||
        session == LIB_NULL || test_x86_nxvm_session_replace_floppy(session, image,
            sizeof(image)) != LIB_STATUS_OK || !test_x86_nxvm_session_floppy_info(session).present ||
        !test_x86_nxvm_session_fdd_matches(session, 80u, 2u, 15u) ||
        test_x86_nxvm_session_floppy_info(session).geometry.bytes_per_sector != 512u ||
        !test_x86_nxvm_session_query_floppy(session, &info) ||
        !info.present || info.geometry.logical_sector_count != 2400u ||
        info.geometry.bytes_per_sector != 512u;
    failed |= x86_nxvm_machine_destroy(session) != LIB_STATUS_OK;
    if (!failed) lib_c_printf("MODEL40-BYOB-BOOT-MEDIA:OK\n");
    return failed;
}
