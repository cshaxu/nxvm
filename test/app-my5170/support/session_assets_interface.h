#ifndef APP_MY5170_TEST_SUPPORT_SESSION_ASSETS_H
#define APP_MY5170_TEST_SUPPORT_SESSION_ASSETS_H

#include "lib/types/memory_interface.h"
#include "app-my5170/machine_construction_interface.h"
#include "nxvm-hardware/board-base/pc_at_rom_interface.h"
#include "nxvm-machine/runtime/machine_interface.h"

static inline void app_my5170_test_support_ibm_5170_assets(nxvm_machine_runtime_assets *assets,
    lib_u8 even[NXVM_HARDWARE_BOARD_BASE_EXTERNAL_PC_AT_ROM_CHIP_BYTES],
    lib_u8 odd[NXVM_HARDWARE_BOARD_BASE_EXTERNAL_PC_AT_ROM_CHIP_BYTES])
{
    lib_memory_set(even, 0xff, NXVM_HARDWARE_BOARD_BASE_EXTERNAL_PC_AT_ROM_CHIP_BYTES);
    lib_memory_set(odd, 0xff, NXVM_HARDWARE_BOARD_BASE_EXTERNAL_PC_AT_ROM_CHIP_BYTES);
    even[NXVM_HARDWARE_BOARD_BASE_EXTERNAL_PC_AT_ROM_CHIP_BYTES - 8u] = 0xf4u;
    *assets = (nxvm_machine_runtime_assets) { .bios = {
        { even, NXVM_HARDWARE_BOARD_BASE_EXTERNAL_PC_AT_ROM_CHIP_BYTES },
        { odd, NXVM_HARDWARE_BOARD_BASE_EXTERNAL_PC_AT_ROM_CHIP_BYTES }
    } };
}

static inline lib_status app_my5170_test_support_create_5170_from_assets(const nxvm_machine_runtime_config *config,
    const nxvm_machine_runtime_assets *assets, nxvm_machine_runtime_instance **out_session)
{
    nxvm_machine_runtime_construction construction;
    lib_status status;

    *out_session = LIB_NULL;
    status = app_my5170_machine_plan_create_5170(config, assets, &construction);
    if (status != LIB_STATUS_OK) return status;
    return nxvm_machine_runtime_create(config, &construction, out_session);
}

static inline lib_status app_my5170_test_support_ibm_5170_session_create(
    const nxvm_machine_runtime_config *requested, nxvm_machine_runtime_instance **out_session)
{
    lib_u8 even[NXVM_HARDWARE_BOARD_BASE_EXTERNAL_PC_AT_ROM_CHIP_BYTES];
    lib_u8 odd[NXVM_HARDWARE_BOARD_BASE_EXTERNAL_PC_AT_ROM_CHIP_BYTES];
    nxvm_machine_runtime_assets assets;
    nxvm_machine_runtime_config config = *requested;

    config.bios_count = 2u;
    app_my5170_test_support_ibm_5170_assets(&assets, even, odd);
    return app_my5170_test_support_create_5170_from_assets(&config, &assets, out_session);
}

#endif
