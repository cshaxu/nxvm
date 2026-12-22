#include "../../x86-nxvm/machine/support/session_checks_interface.h"
#include "x86-nxvm/board-base/pc_at_rom_interface.h"
#include "../support/profile_interface.h"
#include "x86-nxvm/machine/machine_interface.h"
#include "lib/types/scalar_interface.h"
#include <stdio.h>

#include "x86-core-base/machine/machine_interface.h"

int main(void)
{
    lib_u8 image[X86_NXVM_BOARD_EXTERNAL_PC_AT_ROM_BYTES] = {0};
    const x86_nxvm_machine_config config = {
        .bios_count = 1u
    };
    x86_nxvm_machine_assets assets = {0};
    x86_nxvm_machine *session = LIB_NULL;
    x86_core_machine_memory_route route;
    lib_u8 observed[2] = {0};
    lib_u8 overwrite = 0u;
    lib_i32 failed;

    image[0u] = 0x56u;
    image[1u] = 0x78u;
    image[X86_NXVM_BOARD_EXTERNAL_PC_AT_ROM_BYTES - 16u] = 0xf4u;
    assets.bios[0u] = (x86_nxvm_machine_asset_bytes) { image, sizeof(image) };
    failed = vm_test_machine_create_from_assets(&config, &assets, &session) !=
            LIB_STATUS_OK || session == LIB_NULL ||
        test_x86_nxvm_session_observe(session).construction->firmware_provider == LIB_NULL;
    if (!failed) {
        const test_x86_nxvm_session_view view = test_x86_nxvm_session_observe(session);
        failed |= x86_core_machine_memory_query(view.core, 0x000f0000u,
            1u, X86_CORE_MACHINE_MEMORY_ACCESS_READ, &route) != LIB_STATUS_OK ||
            route != X86_CORE_MACHINE_MEMORY_ROUTE_PROVIDER;
        failed |= x86_core_machine_memory_read(view.core, 0x000f0000u,
            observed, sizeof(observed)) != LIB_STATUS_OK || observed[0u] != 0x56u ||
            observed[1u] != 0x78u;
        failed |= x86_core_machine_memory_write(view.core, 0x000f0000u,
            &overwrite, sizeof(overwrite)) != LIB_STATUS_OK;
        failed |= x86_core_machine_memory_read(view.core, 0x000f0000u,
            observed, sizeof(observed)) != LIB_STATUS_OK || observed[0u] != 0x56u ||
            observed[1u] != 0x78u;
    }
    failed |= x86_nxvm_machine_destroy(session) != LIB_STATUS_OK;
    if (failed) return 1;
    printf("NXVM:DEFAULT-PC-AT-ROM-ASSET-MAPPING:OK\n");
    return 0;
}
