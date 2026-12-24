#ifndef MY5160_MACHINE_CONFIG_H
#define MY5160_MACHINE_CONFIG_H

#include "nxvm-machine/runtime/input_interface.h"
#include "nxvm-hardware/board-base/profile_contract_interface.h"
#include "x86-core-base/machine/firmware_interface.h"

#define VM_PROFILE_XT_5160_268_FDD_MEDIA_ID 1u
#define VM_PROFILE_XT_5160_268_HDD_MEDIA_ID 2u
#define VM_PROFILE_XT_5160_268_SYSTEM_ROM_BYTES (64u * 1024u)
#define VM_PROFILE_XT_5160_268_XEBEC_ROM_BYTES (8u * 1024u)
#define VM_PROFILE_XT_5160_268_SYSTEM_ROM_PHYSICAL_START 0x000f0000u
#define VM_PROFILE_XT_5160_268_XEBEC_ROM_PHYSICAL_START 0x000c8000u

typedef struct vm_profile_xt_5160_268_plan_snapshot {
    nxvm_hardware_board_base_contract_values values;
    nxvm_hardware_board_base_plan_topology topology;
} vm_profile_xt_5160_268_plan_snapshot;

lib_status vm_profile_xt_5160_268_plan_create(
    vm_profile_xt_5160_268_plan_snapshot *out_profile,
    lib_bool xebec_rom_present);
lib_status my5160_firmware_prepare(const nxvm_machine_runtime_assets *assets,
    lib_size bios_count, nxvm_machine_runtime_construction *candidate);

#endif
