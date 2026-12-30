#include "lib/types/scalar_interface.h"
#ifndef IBMPC_MACHINE_RUNTIME_MACHINE_PRIVATE_H
#define IBMPC_MACHINE_RUNTIME_MACHINE_PRIVATE_H

#include "ibmpc-machine/runtime/machine_interface.h"

#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "ibmpc-hardware/board-base/media_interface.h"
#include "ibmpc-hardware/board-base/display_interface.h"
#include "lib/base/sync_interface.h"
#include "ibmpc-machine/runtime/control.h"
#include "ibmpc-machine/runtime/fault.h"
#include "ibmpc-machine/runtime/lifecycle.h"
#include "ibmpc-machine/runtime/debug.h"
#include "ibmpc-machine/media/fdd_interface.h"
#include "ibmpc-machine/media/hdd_interface.h"
#include "emulator/machine/machine_interface.h"
#include "ibmpc-hardware/board-base/floppy_interface.h"

struct ibmpc_machine_runtime_instance {
    lib_bool active;
    /* Non-owning composition link. */
    emulator_machine *executor;
    ibmpc_hardware_board_base_plan *board_plan;
    ibmpc_machine_runtime_construction construction;
    x86_core_base_machine_context *x86_core_base_machine_context;
    /* Borrowed from the sole Core attachment lifetime. */
    ibmpc_hardware_board_base_state *board;
    ibmpc_hardware_board_base_dma_request_binding fdc_dma_request;
    ibmpc_machine_media_fdd *floppy[IBMPC_MACHINE_RUNTIME_FLOPPY_SLOT_COUNT];
    ibmpc_machine_media_hdd *fixed_disk[IBMPC_MACHINE_RUNTIME_FIXED_DISK_SLOT_COUNT];
    ibmpc_machine_runtime_debug debug;
    ibmpc_hardware_board_base_media_registry *media_registry;
    ibmpc_hardware_board_base_display_provider_slot *display_provider;
    emulator_machine_executor_callback executor_callback;
    void *executor_callback_context;
    ibmpc_hardware_chips_video_snapshot latest_snapshot;
    lib_bool display_frame_pending;
    lib_u64 display_generation;
    lib_u64 display_snapshot_generation;
    lib_bool display_snapshot_generation_valid;
    lib_u64 last_display_publish_milliseconds;
    ibmpc_machine_runtime_fault_outcome fault_outcome;
    /* The bounded runner owns this single fact for the existing Common
     * boolean driver result.  It distinguishes an abnormal executor unwind
     * from an ordinary product stop without inventing a second Core fault. */
    lib_bool runner_failed;
    ibmpc_machine_runtime_executor_state control;
    ibmpc_machine_runtime_speed speed;
    lib_u64 pacing_host_origin_units;
    lib_u64 pacing_host_units_per_second;
    lib_u64 pacing_core_origin_ticks;
    lib_bool pacing_origin_valid;
};

lib_status ibmpc_machine_runtime_storage_initialize(ibmpc_machine_runtime_instance *machine);
lib_status ibmpc_machine_runtime_apply_cmos_seed(const ibmpc_machine_runtime_instance *session,
    ibmpc_hardware_board_base_plan_topology *topology);
lib_status ibmpc_machine_runtime_storage_finalize(ibmpc_machine_runtime_instance *machine);
lib_status ibmpc_machine_runtime_deliver_emulator_input(ibmpc_machine_runtime_instance *machine,
    const kvm_types_input_event *event);
lib_status ibmpc_machine_runtime_copy_emulator_frame(ibmpc_machine_runtime_instance *machine,
    kvm_types_window_frame_storage *frame, lib_bool *produced);
lib_status ibmpc_machine_runtime_set_emulator_media(ibmpc_machine_runtime_instance *machine, const char *path,
    lib_storage_medium_mode mode);
#endif
