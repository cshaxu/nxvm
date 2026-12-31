#ifndef APP_OB300_BOARD_INTERFACE_H
#define APP_OB300_BOARD_INTERFACE_H

#include "app-ob300/ob300_card_image.h"
#include "ibmpc-hardware/board-base/plan_topology_interface.h"
#include "kvm/types/event_interface.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"

extern const ibmpc_hardware_board_base_config app_ob300_board_configuration;
extern const ibmpc_hardware_board_base_plan_topology app_ob300_board_topology;
extern const x86_core_base_machine_firmware_provider app_ob300_board_firmware;

typedef struct app_ob300_board app_ob300_board;

/* The plan borrows this setup through construction. The resulting Core
 * machine owns the profile and borrows the immutable card images for
 * its lifetime. The profile is usable only after construction succeeds. */
typedef struct app_ob300_board_setup {
    app_ob300_card_image common;
    app_ob300_card_image attribute;
    lib_bool fixed_disk_card_installed;
    app_ob300_board *profile;
} app_ob300_board_setup;

lib_status app_ob300_board_configure(void *owner, ibmpc_hardware_board_base_plan *plan);
/* Display provider takes the same setup as the firmware callbacks. */
lib_status app_ob300_board_capture_display(void *owner, ibmpc_hardware_chips_video_snapshot *out_snapshot);
lib_status app_ob300_board_set_matrix_key(app_ob300_board *board, lib_u8 row,
    lib_u8 column, lib_bool pressed);
void app_ob300_board_set_power_key(app_ob300_board *board, lib_bool pressed);
lib_bool app_ob300_board_handle_power_input(app_ob300_board *board, const kvm_types_input_event *event);
void app_ob300_board_receive_mouse(app_ob300_board *board, lib_i32 dx, lib_i32 dy, lib_u32 buttons);

#endif
