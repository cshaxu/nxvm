#include "../ibmpc-machine/runtime/support/session_checks_interface.h"
#include "ibmpc-hardware/board-base/pc_at_rom_interface.h"
#include "support/profile_interface.h"
#include "ibmpc-machine/runtime/machine_interface.h"
#include "lib/types/scalar_interface.h"
#include <stdio.h>

#include "x86-core-base/machine/machine_interface.h"

int main(void)
{
    lib_u8 image[IBMPC_HARDWARE_BOARD_BASE_EXTERNAL_PC_AT_ROM_BYTES] = {0};
    const ibmpc_machine_runtime_config config = {
        .bios_count = 1u
    };
    ibmpc_machine_runtime_assets assets = {0};
    ibmpc_machine_runtime_instance *session = LIB_NULL;
    x86_core_base_machine_memory_route route;
    lib_u8 observed[2] = {0};
    lib_u8 overwrite = 0u;
    lib_i32 failed;

    image[0u] = 0x56u;
    image[1u] = 0x78u;
    image[IBMPC_HARDWARE_BOARD_BASE_EXTERNAL_PC_AT_ROM_BYTES - 16u] = 0xf4u;
    assets.bios[0u] = (ibmpc_machine_runtime_asset_bytes) { image, sizeof(image) };
    failed = app_default_test_support_machine_create_from_assets(&config, &assets, &session) !=
            LIB_STATUS_OK || session == LIB_NULL ||
        ibmpc_machine_test_runtime_support_session_observe(session).construction->firmware_provider == LIB_NULL;
    if (!failed) {
        const ibmpc_machine_test_runtime_support_session_view view = ibmpc_machine_test_runtime_support_session_observe(session);
        failed |= x86_core_base_machine_memory_query(view.core, 0x000f0000u,
            1u, X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ, &route) != LIB_STATUS_OK ||
            route != X86_CORE_BASE_MACHINE_MEMORY_ROUTE_PROVIDER;
        failed |= x86_core_base_machine_memory_read(view.core, 0x000f0000u,
            observed, sizeof(observed)) != LIB_STATUS_OK || observed[0u] != 0x56u ||
            observed[1u] != 0x78u;
        failed |= x86_core_base_machine_memory_write(view.core, 0x000f0000u,
            &overwrite, sizeof(overwrite)) != LIB_STATUS_OK;
        failed |= x86_core_base_machine_memory_read(view.core, 0x000f0000u,
            observed, sizeof(observed)) != LIB_STATUS_OK || observed[0u] != 0x56u ||
            observed[1u] != 0x78u;
    }
    failed |= ibmpc_machine_runtime_destroy(session) != LIB_STATUS_OK;
    if (failed) return 1;
    printf("NXVM:DEFAULT-PC-AT-ROM-ASSET-MAPPING:OK\n");
    return 0;
}
