#ifndef APP_NXVM_TEST_SUPPORT_ROM_ROM_SESSION_ASSETS_H
#define APP_NXVM_TEST_SUPPORT_ROM_ROM_SESSION_ASSETS_H

#include "lib/types/memory_interface.h"
#include "../profile_interface.h"
#include "nxvm-hardware/board-base/pc_at_rom_interface.h"

static inline void app_nxvm_test_support_rom_default_pc_at_assets(nxvm_machine_runtime_assets *assets,
    lib_u8 rom[NXVM_HARDWARE_BOARD_BASE_EXTERNAL_PC_AT_ROM_BYTES])
{
    lib_memory_set(rom, 0, NXVM_HARDWARE_BOARD_BASE_EXTERNAL_PC_AT_ROM_BYTES);
    rom[NXVM_HARDWARE_BOARD_BASE_EXTERNAL_PC_AT_ROM_BYTES - 16u] = 0xf4u;
    *assets = (nxvm_machine_runtime_assets) { .bios = { { rom, NXVM_HARDWARE_BOARD_BASE_EXTERNAL_PC_AT_ROM_BYTES } } };
}

static inline lib_status app_nxvm_test_support_rom_default_pc_at_session_create(
    const nxvm_machine_runtime_config *requested, nxvm_machine_runtime_instance **out_session)
{
    lib_u8 rom[NXVM_HARDWARE_BOARD_BASE_EXTERNAL_PC_AT_ROM_BYTES];
    nxvm_machine_runtime_assets assets;
    nxvm_machine_runtime_config config = requested == LIB_NULL ? (nxvm_machine_runtime_config) {0} :
        *requested;

    config.bios_count = 1u;
    app_nxvm_test_support_rom_default_pc_at_assets(&assets, rom);
    return app_nxvm_test_support_machine_create_from_assets(&config, &assets, out_session);
}

#endif
