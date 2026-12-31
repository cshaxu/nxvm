#ifndef APP_DEFAULT_TEST_SUPPORT_ROM_ROM_SESSION_ASSETS_H
#define APP_DEFAULT_TEST_SUPPORT_ROM_ROM_SESSION_ASSETS_H

#include "lib/types/memory_interface.h"
#include "../profile_interface.h"
#include "ibmpc-hardware/board-base/pc_at_rom_interface.h"

static inline void app_default_test_support_rom_default_pc_at_assets(ibmpc_machine_runtime_assets *assets,
    lib_u8 rom[IBMPC_HARDWARE_BOARD_BASE_EXTERNAL_PC_AT_ROM_BYTES])
{
    lib_memory_set(rom, 0, IBMPC_HARDWARE_BOARD_BASE_EXTERNAL_PC_AT_ROM_BYTES);
    rom[IBMPC_HARDWARE_BOARD_BASE_EXTERNAL_PC_AT_ROM_BYTES - 16u] = 0xf4u;
    *assets = (ibmpc_machine_runtime_assets) { .bios = { { rom, IBMPC_HARDWARE_BOARD_BASE_EXTERNAL_PC_AT_ROM_BYTES } } };
}

static inline lib_status app_default_test_support_rom_default_pc_at_session_create(
    const ibmpc_machine_runtime_config *requested, ibmpc_machine_runtime_instance **out_session)
{
    lib_u8 rom[IBMPC_HARDWARE_BOARD_BASE_EXTERNAL_PC_AT_ROM_BYTES];
    ibmpc_machine_runtime_assets assets;
    ibmpc_machine_runtime_config config = requested == LIB_NULL ? (ibmpc_machine_runtime_config) {0} :
        *requested;

    config.bios_count = 1u;
    app_default_test_support_rom_default_pc_at_assets(&assets, rom);
    return app_default_test_support_machine_create_from_assets(&config, &assets, out_session);
}

#endif
