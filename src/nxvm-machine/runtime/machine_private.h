#include "lib/types/scalar_interface.h"
#ifndef NXVM_MACHINE_RUNTIME_MACHINE_PRIVATE_H
#define NXVM_MACHINE_RUNTIME_MACHINE_PRIVATE_H

#include "nxvm-machine/runtime/machine_interface.h"

#include "nxvm-hardware/board-base/machine_board_interface.h"
#include "nxvm-hardware/board-base/media_interface.h"
#include "nxvm-hardware/board-base/display_interface.h"
#include "lib/base/sync_interface.h"
#include "nxvm-machine/runtime/control.h"
#include "nxvm-machine/runtime/fault.h"
#include "nxvm-machine/runtime/lifecycle.h"
#include "nxvm-machine/runtime/debug.h"
#include "nxvm-machine/media/fdd_interface.h"
#include "nxvm-machine/media/hdd_interface.h"
#include "emulator/machine/machine_interface.h"
#include "nxvm-hardware/board-base/floppy_interface.h"

struct nxvm_machine_runtime_instance {
    lib_bool active;
    /* Non-owning composition link. */
    emulator_machine *executor;
    nxvm_hardware_board_base_plan *board_plan;
    nxvm_machine_runtime_construction construction;
    x86_core_base_machine_context *x86_core_base_machine_context;
    /* Borrowed from the sole Core attachment lifetime. */
    nxvm_hardware_board_base_state *board;
    nxvm_hardware_board_base_dma_request_binding fdc_dma_request;
    nxvm_machine_media_fdd *floppy[NXVM_MACHINE_RUNTIME_FLOPPY_SLOT_COUNT];
    nxvm_machine_media_hdd *fixed_disk[NXVM_MACHINE_RUNTIME_FIXED_DISK_SLOT_COUNT];
    nxvm_machine_runtime_debug debug;
    nxvm_hardware_board_base_media_registry *media_registry;
    nxvm_hardware_board_base_display_provider_slot *display_provider;
    emulator_machine_executor_callback executor_callback;
    void *executor_callback_context;
    nxvm_hardware_chips_video_snapshot latest_snapshot;
    lib_bool display_frame_pending;
    lib_u64 display_generation;
    lib_u64 display_snapshot_generation;
    lib_bool display_snapshot_generation_valid;
    lib_u64 last_display_publish_milliseconds;
    nxvm_hardware_chips_video_kind display_kind;
    nxvm_machine_runtime_fault_outcome fault_outcome;
    /* The bounded runner owns this single fact for the existing Common
     * boolean driver result.  It distinguishes an abnormal executor unwind
     * from an ordinary product stop without inventing a second Core fault. */
    lib_bool runner_failed;
    nxvm_machine_runtime_control_state control;
    nxvm_machine_runtime_speed speed;
    lib_u64 pacing_host_origin_units;
    lib_u64 pacing_host_units_per_second;
    lib_u64 pacing_core_origin_ticks;
    lib_bool pacing_origin_valid;
    char floppy_image_path[NXVM_MACHINE_RUNTIME_FLOPPY_SLOT_COUNT][1024];
    char fixed_disk_image_path[NXVM_MACHINE_RUNTIME_FIXED_DISK_SLOT_COUNT][1024];
};

lib_status nxvm_machine_runtime_storage_initialize(nxvm_machine_runtime_instance *machine);
lib_status nxvm_machine_runtime_apply_cmos_seed(const nxvm_machine_runtime_instance *session,
    nxvm_hardware_board_base_plan_topology *topology);
lib_status nxvm_machine_runtime_storage_finalize(nxvm_machine_runtime_instance *machine);
lib_status nxvm_machine_runtime_deliver_emulator_input(nxvm_machine_runtime_instance *machine,
    const kvm_types_input_event *event);
lib_status nxvm_machine_runtime_copy_emulator_frame(nxvm_machine_runtime_instance *machine,
    kvm_types_window_frame_storage *frame, lib_bool *produced);
lib_status nxvm_machine_runtime_set_emulator_media(nxvm_machine_runtime_instance *machine, const char *path,
    lib_storage_medium_mode mode);
#endif
