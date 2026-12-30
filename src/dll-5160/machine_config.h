#ifndef DLL_5160_MACHINE_CONFIG_H
#define DLL_5160_MACHINE_CONFIG_H

#include "ibmpc-machine/runtime/input_interface.h"
#include "ibmpc-hardware/board-base/profile_contract_interface.h"
#include "x86-core-base/machine/firmware_interface.h"

#define DLL_5160_FDD_MEDIA_ID 1u
#define DLL_5160_HDD_MEDIA_ID 2u
#define DLL_5160_SYSTEM_ROM_BYTES (64u * 1024u)
#define DLL_5160_XEBEC_ROM_BYTES (8u * 1024u)
#define DLL_5160_SYSTEM_ROM_PHYSICAL_START 0x000f0000u
#define DLL_5160_XEBEC_ROM_PHYSICAL_START 0x000c8000u

typedef struct dll_5160_plan_snapshot {
    ibmpc_hardware_board_base_contract_values values;
    ibmpc_hardware_board_base_plan_topology topology;
} dll_5160_plan_snapshot;

lib_status dll_5160_plan_create(
    dll_5160_plan_snapshot *out_profile,
    lib_bool xebec_rom_present);
lib_status dll_5160_firmware_prepare(const ibmpc_machine_runtime_assets *assets,
    lib_size bios_count, ibmpc_machine_runtime_construction *candidate);

#endif
