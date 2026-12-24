#include "lib/types/memory_interface.h"

#include "nxvm-hardware/board-base/display_interface.h"

struct nxvm_hardware_board_base_display_provider_slot {
    void *snapshot_context;
    nxvm_hardware_board_base_display_snapshot_provider snapshot_provider;
    lib_i32 frozen;
};

lib_status nxvm_hardware_board_base_display_provider_slot_create(
    nxvm_hardware_board_base_display_provider_slot **out_slot)
{
    nxvm_hardware_board_base_display_provider_slot *slot;

    if (out_slot == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_slot = LIB_NULL;
    slot = (nxvm_hardware_board_base_display_provider_slot *)lib_allocate_zero(1u, sizeof(*slot));
    if (slot == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    *out_slot = slot;
    return LIB_STATUS_OK;
}

void nxvm_hardware_board_base_display_provider_slot_bind(
    nxvm_hardware_board_base_display_provider_slot *slot, void *snapshot_context,
    nxvm_hardware_board_base_display_snapshot_provider snapshot_provider)
{
    if (slot == LIB_NULL || slot->frozen) return;
    slot->snapshot_context = snapshot_context;
    slot->snapshot_provider = snapshot_provider;
}

void nxvm_hardware_board_base_display_provider_slot_freeze(
    nxvm_hardware_board_base_display_provider_slot *slot)
{
    if (slot != LIB_NULL) slot->frozen = 1;
}

void nxvm_hardware_board_base_display_provider_slot_destroy(
    nxvm_hardware_board_base_display_provider_slot *slot)
{
    lib_release(slot);
}

lib_status nxvm_hardware_board_base_display_capture_snapshot_from(
    const nxvm_hardware_board_base_display_provider_slot *slot,
    nxvm_hardware_chips_video_snapshot *out_snapshot)
{
    if (slot == LIB_NULL || out_snapshot == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (slot->snapshot_provider == LIB_NULL) return LIB_STATUS_INVALID_STATE;
    return slot->snapshot_provider(slot->snapshot_context, out_snapshot);
}
