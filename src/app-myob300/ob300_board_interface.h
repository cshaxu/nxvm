#ifndef MYOB300_BOARD_INTERFACE_H
#define MYOB300_BOARD_INTERFACE_H

#include "app-myob300/ob300_card_image.h"
#include "nxvm-hardware/board-base/plan_topology_interface.h"
#include "kvm/types/event_interface.h"
#include "nxvm-hardware/board-base/machine_board_interface.h"

extern const nxvm_hardware_board_base_config myob300_board_configuration;
extern const nxvm_hardware_board_base_plan_topology myob300_board_topology;
extern const x86_core_base_machine_firmware_provider myob300_board_firmware;

typedef struct myob300_board myob300_board;

/* The plan borrows this setup through construction. The resulting Core
 * machine owns the profile and borrows the immutable card images for
 * its lifetime. The profile is usable only after construction succeeds. */
typedef struct myob300_board_setup {
    myob300_card_image common;
    myob300_card_image attribute;
    lib_bool fixed_disk_card_installed;
    myob300_board *profile;
} myob300_board_setup;

lib_status myob300_board_configure(void *owner, nxvm_hardware_board_base_plan *plan);
/* Display provider takes the same setup as the firmware callbacks. */
lib_status myob300_board_capture_display(void *owner, nxvm_hardware_chips_video_snapshot *out_snapshot);
lib_status myob300_board_set_matrix_key(myob300_board *board, lib_u8 row,
    lib_u8 column, lib_bool pressed);
void myob300_board_set_power_key(myob300_board *board, lib_bool pressed);
lib_bool myob300_board_handle_power_input(myob300_board *board, const kvm_types_input_event *event);
void myob300_board_receive_mouse(myob300_board *board, lib_i32 dx, lib_i32 dy, lib_u32 buttons);

#endif
