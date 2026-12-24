/* Machine display-provider binding; video values belong to the device. */
#ifndef NXVM_BOARD_DISPLAY_INTERFACE_H
#define NXVM_BOARD_DISPLAY_INTERFACE_H
#include "nxvm-hardware/chips/video/video_values_interface.h"

typedef lib_status (*nxvm_board_display_snapshot_provider)(void *context,
    x86_video_snapshot *out_snapshot);

typedef struct nxvm_board_display_provider_slot nxvm_board_display_provider_slot;

lib_status nxvm_board_display_provider_slot_create(
    nxvm_board_display_provider_slot **out_slot);
void nxvm_board_display_provider_slot_bind(
    nxvm_board_display_provider_slot *slot, void *snapshot_context,
    nxvm_board_display_snapshot_provider snapshot_provider);
void nxvm_board_display_provider_slot_freeze(
    nxvm_board_display_provider_slot *slot);
void nxvm_board_display_provider_slot_destroy(
    nxvm_board_display_provider_slot *slot);
lib_status nxvm_board_display_capture_snapshot_from(
    const nxvm_board_display_provider_slot *slot,
    x86_video_snapshot *out_snapshot);

#endif
