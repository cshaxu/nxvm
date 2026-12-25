#include "kvm/base/window_frame_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/atomic_interface.h"
#include "app-myraidenii/machine/driver_interface.h"

#include "lib/base/sync_interface.h"
#include "lib/base/clock_interface.h"
#include "app-myraidenii/machine/audio_interface.h"

enum {
    /* L1 host-control bound: it creates no guest ticks or timing conversion.
     * It matches the bounded direct selected-set route, keeping control turns
     * below one observed host-frame interval without polling every 256
     * instructions. */
    APP_MYRAIDENII_MACHINE_RUN_INSTRUCTION_QUANTUM = 4096u
};

struct app_myraidenii_machine_context {
    app_myraidenii_core_board *board;
    lib_audio_pcm_stream *stream;
    app_myraidenii_machine_audio *audio;
    emulator_machine_executor_callback executor_callback;
    void *executor_context;
    lib_atomic_i32 stop_requested;
    lib_atomic_i32 wake_requested;
    lib_atomic_i32 failed;
    lib_u32 frame_sequence;
    lib_u64 frame_vblank;
    lib_u64 pacing_host_ms;
    lib_u64 pacing_guest_ticks;
    lib_bool pacing_ready;
    lib_u32 native_pixels[APP_MYRAIDENII_CORE_GRAPHICS_FRAME_PIXELS];
};

/* Bound only the no-audio fallback; the stream already supplies backpressure.
 * Guest time remains owned exclusively by Core. */
static lib_status app_myraidenii_machine_pace(app_myraidenii_machine_context *machine,
    lib_bool *out_ready)
{
    x86_core_base_machine_time_observation observation;
    lib_u64 now, elapsed, whole, remainder, due;

    *out_ready = LIB_FALSE;
    if (x86_core_base_machine_capture_time_observation(app_myraidenii_core_board_machine_get(machine->board),
            &observation) != LIB_STATUS_OK ||
        !observation.pacing_time_available || observation.pacing_ticks_per_second == 0u ||
        observation.pacing_ticks_per_second > LIB_UINT64_MAX / 1000u ||
        lib_base_clock_milliseconds(&now) != LIB_STATUS_OK) return LIB_STATUS_INTERNAL_ERROR;
    if (!machine->pacing_ready || now < machine->pacing_host_ms ||
        observation.elapsed_ticks < machine->pacing_guest_ticks) {
        machine->pacing_host_ms = now;
        machine->pacing_guest_ticks = observation.elapsed_ticks;
        machine->pacing_ready = LIB_TRUE;
    }
    elapsed = observation.elapsed_ticks - machine->pacing_guest_ticks;
    whole = elapsed / observation.pacing_ticks_per_second;
    remainder = elapsed % observation.pacing_ticks_per_second;
    if (machine->pacing_host_ms > LIB_UINT64_MAX - 1000u ||
        whole > (LIB_UINT64_MAX - machine->pacing_host_ms - 1000u) / 1000u)
        return LIB_STATUS_LIMIT_EXCEEDED;
    due = machine->pacing_host_ms + whole * 1000u +
        remainder * 1000u / observation.pacing_ticks_per_second;
    if (now >= due) {
        if (now - due > 100u) {
            machine->pacing_host_ms = now;
            machine->pacing_guest_ticks = observation.elapsed_ticks;
        }
        *out_ready = LIB_TRUE;
        return LIB_STATUS_OK;
    }
    if (lib_atomic_i32_exchange_explicit(&machine->wake_requested, 0,
            LIB_MEMORY_ORDER_SEQ_CST) == 0 &&
        lib_atomic_i32_load_explicit(&machine->stop_requested, LIB_MEMORY_ORDER_SEQ_CST) == 0)
        lib_base_sync_sleep_milliseconds((lib_u32)(due - now > 5u ? 5u : due - now));
    return LIB_STATUS_OK;
}

static void app_myraidenii_machine_fail(app_myraidenii_machine_context *machine)
{
    if (machine != LIB_NULL)
        lib_atomic_i32_store_explicit(&machine->failed, 1, LIB_MEMORY_ORDER_SEQ_CST);
}

static lib_bool app_myraidenii_machine_reset(void *context)
{
    app_myraidenii_machine_context *machine = context;

    if (machine == LIB_NULL || app_myraidenii_machine_audio_clear(machine->audio) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(app_myraidenii_core_board_machine_get(machine->board)) != LIB_STATUS_OK) {
        app_myraidenii_machine_fail(machine);
        return LIB_FALSE;
    }
    machine->frame_vblank = LIB_UINT64_MAX;
    machine->pacing_ready = LIB_FALSE;
    lib_atomic_i32_store_explicit(&machine->stop_requested, 0, LIB_MEMORY_ORDER_SEQ_CST);
    return LIB_TRUE;
}

static lib_bool app_myraidenii_machine_run(void *context)
{
    app_myraidenii_machine_context *machine = context;
    x86_core_base_machine_run_result result;
    lib_status status;

    if (machine == LIB_NULL ||
        lib_atomic_i32_load_explicit(&machine->failed, LIB_MEMORY_ORDER_SEQ_CST) != 0)
        return LIB_FALSE;
    if (machine->executor_callback != LIB_NULL)
        machine->executor_callback(machine->executor_context);
    if (lib_atomic_i32_load_explicit(&machine->stop_requested, LIB_MEMORY_ORDER_SEQ_CST) != 0)
        return LIB_TRUE;
    if (machine->stream == LIB_NULL) {
        lib_bool ready;
        status = app_myraidenii_machine_pace(machine, &ready);
        if (status != LIB_STATUS_OK) {
            app_myraidenii_machine_fail(machine);
            return LIB_FALSE;
        }
        if (!ready) return LIB_TRUE;
    }
    status = x86_core_base_machine_run(app_myraidenii_core_board_machine_get(machine->board),
        (x86_core_base_machine_run_budget){ APP_MYRAIDENII_MACHINE_RUN_INSTRUCTION_QUANTUM, 0u },
        &result);
    if (status != LIB_STATUS_OK || result.reason == X86_CORE_BASE_MACHINE_STOP_FAULT) {
        app_myraidenii_machine_fail(machine);
        return LIB_FALSE;
    }
    if (result.reason == X86_CORE_BASE_MACHINE_STOP_REQUESTED) return LIB_TRUE;
    status = app_myraidenii_machine_audio_drain(machine->audio);
    if (status == LIB_STATUS_LIMIT_EXCEEDED) {
        if (lib_atomic_i32_exchange_explicit(&machine->wake_requested, 0,
                LIB_MEMORY_ORDER_SEQ_CST) != 0) return LIB_TRUE;
        status = lib_audio_pcm_stream_wait_writable(machine->stream);
        if (status == LIB_STATUS_INVALID_STATE &&
            lib_atomic_i32_load_explicit(&machine->stop_requested,
                LIB_MEMORY_ORDER_SEQ_CST) != 0) return LIB_TRUE;
        if (status == LIB_STATUS_INVALID_STATE &&
            lib_atomic_i32_exchange_explicit(&machine->wake_requested, 0,
                LIB_MEMORY_ORDER_SEQ_CST) != 0) return LIB_TRUE;
    }
    if (status != LIB_STATUS_OK) {
        app_myraidenii_machine_fail(machine);
        return LIB_FALSE;
    }
    if (result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT) {
        lib_u8 advanced = LIB_FALSE;

        if (x86_core_base_machine_advance_to_next_deadline(app_myraidenii_core_board_machine_get(machine->board),
                &advanced) != LIB_STATUS_OK) {
            app_myraidenii_machine_fail(machine);
            return LIB_FALSE;
        }
        if (advanced == LIB_FALSE) lib_base_sync_yield();
    }
    if (machine->executor_callback != LIB_NULL)
        machine->executor_callback(machine->executor_context);
    return LIB_TRUE;
}

static void app_myraidenii_machine_request_stop(void *context)
{
    app_myraidenii_machine_context *machine = context;

    if (machine == LIB_NULL) return;
    lib_atomic_i32_store_explicit(&machine->stop_requested, 1, LIB_MEMORY_ORDER_SEQ_CST);
    (void)x86_core_base_machine_request_stop(app_myraidenii_core_board_machine_get(machine->board));
    if (machine->stream != LIB_NULL)
        (void)lib_audio_pcm_stream_cancel_wait(machine->stream);
}

static void app_myraidenii_machine_request_wake(void *context)
{
    app_myraidenii_machine_context *machine = context;

    if (machine == LIB_NULL) return;
    lib_atomic_i32_store_explicit(&machine->wake_requested, 1, LIB_MEMORY_ORDER_SEQ_CST);
    if (machine->stream != LIB_NULL)
        (void)lib_audio_pcm_stream_cancel_wait(machine->stream);
}

static void app_myraidenii_machine_set_heartbeat(void *context, lib_bool enabled)
{
    app_myraidenii_machine_context *machine = context;
    lib_status status = LIB_STATUS_OK;

    if (machine == LIB_NULL) return;
    machine->pacing_ready = LIB_FALSE;
    if (enabled == LIB_FALSE) {
        status = app_myraidenii_machine_audio_clear(machine->audio);
        if (status == LIB_STATUS_OK && machine->stream != LIB_NULL)
            status = lib_audio_pcm_stream_set_active(machine->stream, LIB_FALSE);
    } else if (machine->stream != LIB_NULL) {
        status = lib_audio_pcm_stream_set_active(machine->stream, LIB_TRUE);
    }
    if (status != LIB_STATUS_OK) app_myraidenii_machine_fail(machine);
}

static void app_myraidenii_machine_set_executor_callback(void *context,
    emulator_machine_executor_callback callback, void *callback_context)
{
    app_myraidenii_machine_context *machine = context;

    if (machine == LIB_NULL) return;
    machine->executor_callback = callback;
    machine->executor_context = callback_context;
}

/* Host-key policy (L1), shared by delivery and resume reconciliation. */
static const struct {
    lib_key key;
    app_myraidenii_core_board_control control;
} app_myraidenii_machine_controls[] = {
    { LIB_KEY_UP, APP_MYRAIDENII_CORE_BOARD_CONTROL_PLAYER_1_UP },
    { LIB_KEY_DOWN, APP_MYRAIDENII_CORE_BOARD_CONTROL_PLAYER_1_DOWN },
    { LIB_KEY_LEFT, APP_MYRAIDENII_CORE_BOARD_CONTROL_PLAYER_1_LEFT },
    { LIB_KEY_RIGHT, APP_MYRAIDENII_CORE_BOARD_CONTROL_PLAYER_1_RIGHT },
    { 'Z', APP_MYRAIDENII_CORE_BOARD_CONTROL_PLAYER_1_BUTTON_1 },
    { 'X', APP_MYRAIDENII_CORE_BOARD_CONTROL_PLAYER_1_BUTTON_2 },
    { 'W', APP_MYRAIDENII_CORE_BOARD_CONTROL_PLAYER_2_UP },
    { 'S', APP_MYRAIDENII_CORE_BOARD_CONTROL_PLAYER_2_DOWN },
    { 'A', APP_MYRAIDENII_CORE_BOARD_CONTROL_PLAYER_2_LEFT },
    { 'D', APP_MYRAIDENII_CORE_BOARD_CONTROL_PLAYER_2_RIGHT },
    { 'J', APP_MYRAIDENII_CORE_BOARD_CONTROL_PLAYER_2_BUTTON_1 },
    { 'K', APP_MYRAIDENII_CORE_BOARD_CONTROL_PLAYER_2_BUTTON_2 },
    { '1', APP_MYRAIDENII_CORE_BOARD_CONTROL_START_1 },
    { '2', APP_MYRAIDENII_CORE_BOARD_CONTROL_START_2 },
    { '5', APP_MYRAIDENII_CORE_BOARD_CONTROL_COIN_1 },
    { '6', APP_MYRAIDENII_CORE_BOARD_CONTROL_COIN_2 },
    { LIB_KEY_F2, APP_MYRAIDENII_CORE_BOARD_CONTROL_SERVICE }
};

lib_bool app_myraidenii_machine_release_inputs(emulator_machine *machine)
{
    kvm_types_input_event event = { .type = KVM_TYPES_EVENT_KEY };
    if (machine == LIB_NULL) return LIB_FALSE;
    for (lib_size i = 0; i < sizeof(app_myraidenii_machine_controls) / sizeof(app_myraidenii_machine_controls[0]); ++i) {
        event.data.key.key = app_myraidenii_machine_controls[i].key;
        if (emulator_machine_enqueue_input(machine, &event) != LIB_STATUS_OK) return LIB_FALSE;
    }
    return LIB_TRUE;
}

static lib_bool app_myraidenii_machine_control_for_key(lib_key key,
    app_myraidenii_core_board_control *out_control)
{
    if (out_control == LIB_NULL) return LIB_FALSE;
    for (lib_size i = 0; i < sizeof(app_myraidenii_machine_controls) / sizeof(app_myraidenii_machine_controls[0]); ++i) {
        if (app_myraidenii_machine_controls[i].key == key) {
            *out_control = app_myraidenii_machine_controls[i].control;
            return LIB_TRUE;
        }
    }
    return LIB_FALSE;
}

static void app_myraidenii_machine_deliver_input(void *context, const kvm_types_input_event *event)
{
    app_myraidenii_machine_context *machine = context;
    app_myraidenii_core_board_control control;

    if (machine == LIB_NULL || event == LIB_NULL || event->type != KVM_TYPES_EVENT_KEY ||
        !app_myraidenii_machine_control_for_key(event->data.key.key, &control)) return;
    if (app_myraidenii_core_board_set_control(machine->board, control,
        event->data.key.pressed) != LIB_STATUS_OK)
        app_myraidenii_machine_fail(machine);
}

static lib_status app_myraidenii_machine_copy_frame(void *context,
    kvm_types_window_frame_storage *out_frame,
    lib_bool *out_produced)
{
    app_myraidenii_machine_context *machine = context;
    app_myraidenii_core_board_video_observation observation;
    kvm_types_window_graphics_frame *graphics;
    lib_status status;

    if (out_produced == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_produced = LIB_FALSE;
    if (machine == LIB_NULL || out_frame == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    status = app_myraidenii_core_board_video_observation_get(machine->board, &observation);
    if (status != LIB_STATUS_OK) return status;
    if (machine->frame_vblank == observation.vblank_events) return LIB_STATUS_OK;
    status = app_myraidenii_core_board_frame_copy(machine->board, machine->native_pixels,
        APP_MYRAIDENII_CORE_GRAPHICS_FRAME_PIXELS);
    if (status != LIB_STATUS_OK) return status;
    status = kvm_base_window_frame_prepare_graphics(out_frame,
        APP_MYRAIDENII_CORE_GRAPHICS_FRAME_HEIGHT, APP_MYRAIDENII_CORE_GRAPHICS_FRAME_WIDTH,
        APP_MYRAIDENII_CORE_GRAPHICS_FRAME_HEIGHT);
    if (status != LIB_STATUS_OK) return status;
    graphics = out_frame->data.graphics;
    for (lib_u32 y = 0u; y < APP_MYRAIDENII_CORE_GRAPHICS_FRAME_HEIGHT; ++y) {
        for (lib_u32 x = 0u; x < APP_MYRAIDENII_CORE_GRAPHICS_FRAME_WIDTH; ++x) {
            graphics->pixels[(APP_MYRAIDENII_CORE_GRAPHICS_FRAME_WIDTH - 1u - x) *
                APP_MYRAIDENII_CORE_GRAPHICS_FRAME_HEIGHT + y] =
                machine->native_pixels[y * APP_MYRAIDENII_CORE_GRAPHICS_FRAME_WIDTH + x];
        }
    }
    machine->frame_vblank = observation.vblank_events;
    out_frame->frame.sequence = ++machine->frame_sequence;
    *out_produced = LIB_TRUE;
    return LIB_STATUS_OK;
}

lib_status app_myraidenii_machine_create(app_myraidenii_core_board *board, lib_audio_pcm_stream *stream,
    app_myraidenii_machine_context **out_machine)
{
    app_myraidenii_machine_context *machine;
    lib_status status;

    if (out_machine == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_machine = LIB_NULL;
    if (board == LIB_NULL || app_myraidenii_core_board_machine_get(board) == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    machine = lib_allocate_zero(1u, sizeof(*machine));
    if (machine == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    machine->board = board;
    machine->frame_vblank = LIB_UINT64_MAX;
    lib_atomic_i32_initialize(&machine->stop_requested, 0);
    lib_atomic_i32_initialize(&machine->wake_requested, 0);
    lib_atomic_i32_initialize(&machine->failed, 0);
    status = app_myraidenii_machine_audio_create(board, stream, &machine->audio);
    if (status != LIB_STATUS_OK) {
        lib_release(machine);
        return status;
    }
    machine->stream = stream;
    *out_machine = machine;
    return LIB_STATUS_OK;
}

lib_status app_myraidenii_machine_driver_get(app_myraidenii_machine_context *machine,
    emulator_machine_driver *out_driver)
{
    if (machine == LIB_NULL || out_driver == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_driver = (emulator_machine_driver) {
        .context = machine,
        .reset = app_myraidenii_machine_reset,
        .run = app_myraidenii_machine_run,
        .request_stop = app_myraidenii_machine_request_stop,
        .request_wake = app_myraidenii_machine_request_wake,
        .set_heartbeat = app_myraidenii_machine_set_heartbeat,
        .set_executor_callback = app_myraidenii_machine_set_executor_callback,
        .deliver_input = app_myraidenii_machine_deliver_input,
        .copy_frame = app_myraidenii_machine_copy_frame
    };
    return LIB_STATUS_OK;
}

lib_status app_myraidenii_machine_destroy(app_myraidenii_machine_context **machine)
{
    lib_status status;

    if (machine == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (*machine == LIB_NULL) return LIB_STATUS_OK;
    if ((*machine)->stream != LIB_NULL) {
        status = lib_audio_pcm_stream_destroy(&(*machine)->stream);
        if (status != LIB_STATUS_OK) return status;
    }
    app_myraidenii_machine_audio_destroy((*machine)->audio);
    lib_release(*machine);
    *machine = LIB_NULL;
    return LIB_STATUS_OK;
}
