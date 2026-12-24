#ifndef NXVM_MACHINE_RUNTIME_PREPARATION_INTERFACE_H
#define NXVM_MACHINE_RUNTIME_PREPARATION_INTERFACE_H

#include "nxvm-machine/runtime/input_interface.h"

/* Call begin before allocating a candidate; out_construction has no owned
 * context on failure. finish consumes the candidate lifetime: it releases on
 * failure or publishes one copied construction for nxvm_machine_runtime_create to own.
 * Inputs and output are distinct values; callbacks/context remain caller-owned. */
lib_status nxvm_machine_runtime_construction_begin(const nxvm_machine_runtime_config *config,
    const nxvm_machine_runtime_assets *assets, nxvm_machine_runtime_construction *out_construction);
lib_status nxvm_machine_runtime_construction_finish(nxvm_machine_runtime_construction *candidate,
    const nxvm_machine_runtime_config *config, const nxvm_machine_runtime_assets *assets,
    lib_status status, nxvm_machine_runtime_construction *out_construction);

/* Exact-size byte preparation, without interpreting ROM layout or model. */
lib_status nxvm_machine_runtime_asset_copy(lib_u8 *destination, lib_size expected,
    nxvm_machine_runtime_asset_bytes source);

/* Eligibility is a copied App policy, not inferred from a default kind.
 * Each bit is 1u << nxvm_hardware_board_base_floppy_kind. PROFILE_DEFAULT uses default_kind. */
lib_status nxvm_machine_runtime_floppy_select(const nxvm_machine_runtime_config *config,
    nxvm_hardware_board_base_floppy_kind default_kind, lib_u32 allowed_kinds,
    nxvm_hardware_board_base_floppy_kind *out_media);

#endif
