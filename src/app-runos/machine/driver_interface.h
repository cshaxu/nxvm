#ifndef APP_RUNOS_MACHINE_DRIVER_INTERFACE_H
#define APP_RUNOS_MACHINE_DRIVER_INTERFACE_H

#include "kvm/base/window_frame_interface.h"
#include "../board/display_interface.h"
#include "../board/ide_interface.h"
#include "../board/net_interface.h"
#include "../board/ohci_interface.h"
#include "../board/optical_pci_interface.h"
#include "lib/types/atomic_interface.h"
#include "lib/base/sync_interface.h"
#include "lib/types/win32/sync_interface.h"
#include "lib/types/win32/scalar_interface.h"
#include "emulator/machine/machine_interface.h"
#include "x86-core-base/machine/machine_interface.h"

#define APP_RUNOS_MACHINE_MAX_WAIT_MS 10u
#define APP_RUNOS_MACHINE_TIMER_PERIOD_MS 1u

typedef struct app_runos_machine_heartbeat {
    lib_u64 frequency;
    lib_u64 anchor;
    lib_u64 active_counts;
    lib_u64 target_ticks;
    lib_u64 device_deadline;
    lib_u64 next_video;
    lib_u64 viewport_due;
    lib_u64 vga_retry;
    lib_u64 next_key_frame, key_until;
    lib_u8 motion_frames;
    lib_u32 device_budget_us;
    lib_u64 cpu_anchor;
    lib_u64 cpu_active;
    lib_bool cpu_unavailable;
    lib_u32 wait_us;
    lib_bool enabled;
    lib_status status;
} app_runos_machine_heartbeat;

/* A short host wait can expire between the index and data accesses
 * of an interrupt handler. Charge execution against device time while
 * leaving the host timer and earlier display or DMA deadlines intact. */
static inline lib_u32 app_runos_machine_budget_us(const app_runos_machine_heartbeat *clock,
    lib_u32 delay, lib_bool armed, lib_bool writing)
{
    if (writing) return delay;
    if (!armed) return 1000u;
    if (delay == clock->wait_us && delay < clock->device_budget_us)
        delay = clock->device_budget_us;
    return delay > 4000u ? 4000u : delay;
}

/* When two deadlines share a host timer period, allow a wake within
 * their separation. Only the running VP's one-shot changes. Settlement
 * still uses measured time and the VP retains its full device budget. */
static inline lib_u32 app_runos_machine_retrace_wake_us(const app_runos_machine_heartbeat *clock,
    lib_u32 delay, lib_bool vsync)
{
    if (!vsync || delay != clock->wait_us || delay > APP_RUNOS_MACHINE_TIMER_PERIOD_MS * 1000u ||
        clock->device_deadline <= clock->target_ticks || clock->next_video <= clock->device_deadline)
        return delay;
    const lib_u64 separation = clock->next_video - clock->device_deadline;
    if (separation >= delay * 1000u) return delay;
    return (lib_u32)((separation + 999u) / 1000u);
}

/* A slice can publish an edge before host settlement. Leave its
 * successor for the next slice so the guest can acknowledge the IRQ. */
static inline lib_bool app_runos_machine_deadline_crossed(const app_runos_machine_heartbeat *clock,
    lib_u64 elapsed_ticks)
{
    return clock->device_deadline && elapsed_ticks >= clock->device_deadline;
}

/* Private driver state. Stop, boot status and wake cross executor ownership. */
typedef struct app_runos_machine_target {
    struct ID3D11Texture2D *surface, *staging;
    struct ID3D11RenderTargetView *view, *srgb_view;
    lib_u32 width, height;
} app_runos_machine_target;

/* Keep small compositor inputs without increasing the retained pixel budget. */
enum { APP_RUNOS_MACHINE_VIEWS = 24, APP_RUNOS_MACHINE_VIEW_PIXELS = 16u * 1024 * 1024 };

typedef struct app_runos_machine_input {
    struct ID3D11ShaderResourceView *view;
    lib_u8 *pixels;
    lib_u32 width, height, format, offset;
} app_runos_machine_input;

typedef struct app_runos_machine_completion {
    struct ID3D11Query *event;
    lib_u32 read_x, read_y, read_width, read_rows;
} app_runos_machine_completion;

typedef struct app_runos_machine_gpu {
    struct ID3D11Device *device;
    struct ID3D11DeviceContext *context;
    struct app_runos_machine_states *states;
    app_runos_machine_target target, spare;
    struct ID3D11Texture2D *depth, *depth_upload, *depth_staging;
    struct ID3D11DepthStencilView *depth_view;
    lib_u32 depth_bytes;
    app_runos_machine_completion front, back;
    app_runos_board_render filters[APP_RUNOS_BOARD_LIST_LIMIT];
    lib_u32 filter_count;
    struct ID3D11DeviceContext3 *notifier;
    lib_win32_handle ready, flush;
    lib_u64 last_flush_ms;
    struct ID3D11VertexShader *strip_vertex;
    struct ID3D11PixelShader *strip_pixel, *depth_pixel, *image_pixel, *filter_pixel;
    struct ID3D11Buffer *parameters;
    struct ID3D11VertexShader *vertex;
    struct ID3D11PixelShader *pixel, *linear_pixel;
    app_runos_machine_input input[APP_RUNOS_BOARD_SAMPLERS];
    app_runos_machine_input recent[APP_RUNOS_MACHINE_VIEWS];
    lib_bool read_depth, submitted, examined;
} app_runos_machine_gpu;

/* When device time extends the VP budget, let the already armed host
 * timer bound this interrupt opportunity. A render wake stays signalled
 * for GPU service at the next boundary. */
static inline lib_win32_handle app_runos_machine_slice_event(const app_runos_machine_gpu *gpu,
    lib_u32 budget_us, lib_u32 delay_us, lib_win32_handle network)
{
    return gpu->submitted && budget_us <= delay_us ? gpu->ready : network;
}

typedef struct app_runos_machine_span {
    lib_uptr key;
    lib_size first, end, left, right;
} app_runos_machine_span;

typedef struct app_runos_machine_history {
    kvm_types_window_frame_storage previous;
    /* Writer, latest, and two pins for each of the paired consumers. */
    app_runos_machine_span pending[6];
} app_runos_machine_history;

typedef struct app_runos_machine_engine {
    app_runos_machine_gpu gpu;
    x86_core_base_machine_context *core;
    emulator_machine *host;
    struct ibmpc_hardware_board_base_state *board;
    struct app_runos_board_power *power;
    lib_win32_handle wake;
    lib_win32_handle timer;
    lib_bool timer_period;
    PTP_WAIT listener, device_listener;
    lib_base_sync_event *transition;
    lib_atomic_i32 stop;
    lib_atomic_i32 started;
    emulator_machine_executor_callback callback;
    void *callback_context;
    lib_atomic_i32 button;
    lib_atomic_u32 viewport;
    app_runos_board_pci_bus pci;
    app_runos_board_net net[2];
    unsigned adapters;
    app_runos_board_ide ide;
    app_runos_board_ohci *usb;
    app_runos_board_scsi *scsi;
    app_runos_board_display display;
    lib_bool linear_presented;
    lib_bool indexed_frame;
    app_runos_machine_history history;
    lib_u64 indexed_generation;
    lib_bool halted;
    app_runos_machine_heartbeat clock;
    /* Executor writes only on terminal failure. Read after the state transition. */
    char failure[256];
} app_runos_machine_engine;

/* Once per zero-initialized engine. Release only after the executor joins. */
lib_bool app_runos_machine_request_power_button(app_runos_machine_engine *engine);
void app_runos_machine_request_viewport(app_runos_machine_engine *engine, lib_u32 size);
lib_status app_runos_machine_wake_create(app_runos_machine_engine *engine);
lib_bool app_runos_machine_gpu_cold(const app_runos_machine_gpu *gpu);
void app_runos_machine_gpu_destroy(app_runos_machine_gpu *gpu);
void app_runos_machine_gpu_resume(app_runos_machine_engine *engine);
void app_runos_machine_gpu_service(app_runos_machine_engine *engine);
void app_runos_machine_wake_destroy(app_runos_machine_engine *engine);
lib_status app_runos_machine_speed(const app_runos_machine_engine *engine, char *text, lib_size capacity);
lib_u64 app_runos_machine_process_time_100ns(void);
lib_status app_runos_machine_sample_ticks(const void *context, lib_u64 *ticks);
void app_runos_machine_heartbeat_set(app_runos_machine_heartbeat *clock, lib_bool enabled);
lib_status app_runos_machine_settle(app_runos_machine_engine *engine);
emulator_machine_driver app_runos_machine_driver(app_runos_machine_engine *engine);

lib_bool app_runos_machine_viewport_ready(app_runos_machine_heartbeat *clock, lib_bool changed);
void app_runos_machine_key_activity(app_runos_machine_heartbeat *clock, lib_bool vsync);
lib_bool app_runos_machine_frame_due(app_runos_machine_heartbeat *clock, lib_u32 period);
lib_u32 app_runos_machine_frame_wait_us(const app_runos_machine_heartbeat *clock, lib_bool vsync);
lib_bool app_runos_machine_vga_transition(app_runos_machine_heartbeat *clock, lib_status capture);
lib_status app_runos_machine_scanout(app_runos_machine_history *history, kvm_types_window_frame_storage *writer,
    const ibmpc_hardware_chips_svga_raster *view, const lib_u32 *ramp, app_runos_board_damage *damage, lib_bool *produced);
lib_status app_runos_machine_capture(void *context, kvm_types_window_frame_storage *window,
    lib_bool *produced);
void app_runos_machine_print_frame(void *context, const kvm_types_window_frame *frame);

#endif
