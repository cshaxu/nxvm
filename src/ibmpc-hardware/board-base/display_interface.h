/* Machine display-provider binding; video values belong to the device. */
#ifndef IBMPC_HARDWARE_BOARD_BASE_DISPLAY_INTERFACE_H
#define IBMPC_HARDWARE_BOARD_BASE_DISPLAY_INTERFACE_H
#include "ibmpc-hardware/chips/video/video_values_interface.h"

typedef lib_status (*ibmpc_hardware_board_base_display_snapshot_provider)(void *context,
    ibmpc_hardware_chips_video_snapshot *out_snapshot);

typedef struct ibmpc_hardware_board_base_display_provider_slot ibmpc_hardware_board_base_display_provider_slot;

lib_status ibmpc_hardware_board_base_display_provider_slot_create(
    ibmpc_hardware_board_base_display_provider_slot **out_slot);
void ibmpc_hardware_board_base_display_provider_slot_bind(
    ibmpc_hardware_board_base_display_provider_slot *slot, void *snapshot_context,
    ibmpc_hardware_board_base_display_snapshot_provider snapshot_provider);
void ibmpc_hardware_board_base_display_provider_slot_freeze(
    ibmpc_hardware_board_base_display_provider_slot *slot);
void ibmpc_hardware_board_base_display_provider_slot_destroy(
    ibmpc_hardware_board_base_display_provider_slot *slot);
lib_status ibmpc_hardware_board_base_display_capture_snapshot_from(
    const ibmpc_hardware_board_base_display_provider_slot *slot,
    ibmpc_hardware_chips_video_snapshot *out_snapshot);

#endif
