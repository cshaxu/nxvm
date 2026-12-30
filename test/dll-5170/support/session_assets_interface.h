#ifndef DLL_5170_TEST_SUPPORT_SESSION_ASSETS_H
#define DLL_5170_TEST_SUPPORT_SESSION_ASSETS_H

#include "lib/types/memory_interface.h"
#include "dll-5170/machine_construction_interface.h"
#include "ibmpc-hardware/board-base/pc_at_rom_interface.h"
#include "ibmpc-machine/runtime/machine_interface.h"

static inline void dll_5170_test_support_ibm_5170_assets(ibmpc_machine_runtime_assets *assets,
    lib_u8 even[IBMPC_HARDWARE_BOARD_BASE_EXTERNAL_PC_AT_ROM_CHIP_BYTES],
    lib_u8 odd[IBMPC_HARDWARE_BOARD_BASE_EXTERNAL_PC_AT_ROM_CHIP_BYTES])
{
    lib_memory_set(even, 0xff, IBMPC_HARDWARE_BOARD_BASE_EXTERNAL_PC_AT_ROM_CHIP_BYTES);
    lib_memory_set(odd, 0xff, IBMPC_HARDWARE_BOARD_BASE_EXTERNAL_PC_AT_ROM_CHIP_BYTES);
    even[IBMPC_HARDWARE_BOARD_BASE_EXTERNAL_PC_AT_ROM_CHIP_BYTES - 8u] = 0xf4u;
    *assets = (ibmpc_machine_runtime_assets) { .bios = {
        { even, IBMPC_HARDWARE_BOARD_BASE_EXTERNAL_PC_AT_ROM_CHIP_BYTES },
        { odd, IBMPC_HARDWARE_BOARD_BASE_EXTERNAL_PC_AT_ROM_CHIP_BYTES }
    } };
}

static inline lib_status dll_5170_test_support_create_5170_from_assets(const ibmpc_machine_runtime_config *config,
    const ibmpc_machine_runtime_assets *assets, ibmpc_machine_runtime_instance **out_session)
{
    ibmpc_machine_runtime_construction construction;
    lib_status status;

    *out_session = LIB_NULL;
    status = dll_5170_machine_plan_create_5170(config, assets, &construction);
    if (status != LIB_STATUS_OK) return status;
    return ibmpc_machine_runtime_create(config, &construction, out_session);
}

static inline lib_status dll_5170_test_support_ibm_5170_session_create(
    const ibmpc_machine_runtime_config *requested, ibmpc_machine_runtime_instance **out_session)
{
    lib_u8 even[IBMPC_HARDWARE_BOARD_BASE_EXTERNAL_PC_AT_ROM_CHIP_BYTES];
    lib_u8 odd[IBMPC_HARDWARE_BOARD_BASE_EXTERNAL_PC_AT_ROM_CHIP_BYTES];
    ibmpc_machine_runtime_assets assets;
    ibmpc_machine_runtime_config config = *requested;

    config.bios_count = 2u;
    dll_5170_test_support_ibm_5170_assets(&assets, even, odd);
    return dll_5170_test_support_create_5170_from_assets(&config, &assets, out_session);
}

#endif
