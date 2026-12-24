/* Machine display-provider binding; video values belong to the device. */
#ifndef NXVM_HARDWARE_BOARD_BASE_DISPLAY_INTERFACE_H
#define NXVM_HARDWARE_BOARD_BASE_DISPLAY_INTERFACE_H
#include "nxvm-hardware/chips/video/video_values_interface.h"

typedef lib_status (*nxvm_hardware_board_base_display_snapshot_provider)(void *context,
    nxvm_hardware_chips_video_snapshot *out_snapshot);

typedef struct nxvm_hardware_board_base_display_provider_slot nxvm_hardware_board_base_display_provider_slot;

lib_status nxvm_hardware_board_base_display_provider_slot_create(
    nxvm_hardware_board_base_display_provider_slot **out_slot);
void nxvm_hardware_board_base_display_provider_slot_bind(
    nxvm_hardware_board_base_display_provider_slot *slot, void *snapshot_context,
    nxvm_hardware_board_base_display_snapshot_provider snapshot_provider);
void nxvm_hardware_board_base_display_provider_slot_freeze(
    nxvm_hardware_board_base_display_provider_slot *slot);
void nxvm_hardware_board_base_display_provider_slot_destroy(
    nxvm_hardware_board_base_display_provider_slot *slot);
lib_status nxvm_hardware_board_base_display_capture_snapshot_from(
    const nxvm_hardware_board_base_display_provider_slot *slot,
    nxvm_hardware_chips_video_snapshot *out_snapshot);

#endif
