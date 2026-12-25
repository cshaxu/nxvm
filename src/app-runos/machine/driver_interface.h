#ifndef RUNOS_MACHINE_DRIVER_H
#define RUNOS_MACHINE_DRIVER_H

#include "kvm/base/window_frame_interface.h"
#include "../board/display_interface.h"
#include "../board/ide_interface.h"
#include "../board/ohci_interface.h"
#include "../board/optical_pci_interface.h"
#include "lib/types/atomic_interface.h"
#include "lib/base/sync_interface.h"
#include "lib/types/win32/sync_interface.h"
#include "lib/types/win32/scalar_interface.h"
#include "emulator/machine/machine_interface.h"
#include "x86-core-base/machine/machine_interface.h"

#define RUNOS_MAX_WAIT_MS 10u

typedef struct runos_heartbeat {
    lib_u64 frequency;
    lib_u64 anchor;
    lib_u64 active_counts;
    lib_u64 target_ticks;
    lib_u64 next_video;
    lib_u64 viewport_due;
    lib_u64 vga_retry;
    lib_u64 next_key_frame, key_until;
    lib_u8 motion_frames;
    lib_u64 cpu_anchor;
    lib_u64 cpu_active;
    lib_bool cpu_unavailable;
    lib_u32 wait_us;
    lib_bool enabled;
    lib_status status;
} runos_heartbeat;

/* Private driver state. Stop, boot status, display preference and wake cross executor ownership. */
typedef struct runos_engine {
    x86_core_base_machine_context *core;
    emulator_machine *host;
    struct nxvm_hardware_board_base_state *board;
    struct runos_power *power;
    lib_win32_handle wake;
    lib_win32_handle timer;
    PTP_WAIT listener;
    lib_base_sync_event *transition;
    lib_atomic_i32 stop;
    lib_atomic_i32 started;
    emulator_machine_executor_callback callback;
    void *callback_context;
    lib_atomic_i32 window;
    lib_atomic_i32 button;
    lib_atomic_u32 viewport;
    lib_bool window_presented;
    runos_pci_bus pci;
    runos_ide ide;
    runos_ohci *usb;
    runos_scsi *scsi;
    runos_display display;
    lib_bool linear_presented;
    lib_bool indexed_frame;
    kvm_types_window_frame_storage previous;
    lib_u64 indexed_generation;
    lib_bool indexed_window;
    lib_bool halted;
    runos_heartbeat clock;
    /* Executor writes only on terminal failure. Read after the state transition. */
    char failure[256];
} runos_engine;

/* Once per zero-initialized engine. Release only after the executor joins. */
lib_bool runos_request_power_button(runos_engine *engine);
void runos_request_viewport(runos_engine *engine, lib_u32 size);
lib_status runos_wake_create(runos_engine *engine);
void runos_wake_destroy(runos_engine *engine);
lib_status runos_speed(const runos_engine *engine, char *text, lib_size capacity);
lib_u64 runos_process_time_100ns(void);
void runos_heartbeat_set(runos_heartbeat *clock, lib_bool enabled);
lib_status runos_settle(runos_engine *engine);
emulator_machine_driver runos_driver(runos_engine *engine);

lib_bool runos_viewport_ready(runos_heartbeat *clock, lib_bool changed);
void runos_key_activity(runos_heartbeat *clock);
lib_bool runos_frame_due(runos_heartbeat *clock, lib_u32 period);
lib_u32 runos_frame_wait_us(const runos_heartbeat *clock);
lib_bool runos_vga_transition(runos_heartbeat *clock, lib_status capture);
lib_status runos_scanout(kvm_types_window_frame_storage *previous, kvm_types_window_frame_storage *writer,
    const nxvm_hardware_chips_svga_raster *view, lib_bool *produced);
lib_status runos_capture(void *context, kvm_types_window_frame_storage *window,
    lib_bool *produced);
void runos_print_frame(void *context, const kvm_types_window_frame *frame);

#endif
