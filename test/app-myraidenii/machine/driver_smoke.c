#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"
#include "lib/audio/pcm/stream_interface.h"
#include "app-myraidenii/machine/driver_interface.h"

static lib_i32 app_myraidenii_test_machine_reset_count;
static lib_i32 app_myraidenii_test_machine_run_count;
static lib_i32 app_myraidenii_test_machine_stop_count;
static lib_i32 app_myraidenii_test_machine_stream_clear_count;
static lib_i32 app_myraidenii_test_machine_stream_active_count;
static lib_i32 app_myraidenii_test_machine_stream_cancel_count;
static lib_i32 app_myraidenii_test_machine_stream_destroy_count;
static lib_i32 app_myraidenii_test_machine_frame_copy_count;
static lib_status app_myraidenii_test_machine_frame_status = LIB_STATUS_OK;
static lib_status app_myraidenii_test_machine_video_status = LIB_STATUS_OK;
static lib_u64 app_myraidenii_test_machine_video_vblanks;
static lib_i32 app_myraidenii_test_machine_callback_count;
static lib_status app_myraidenii_test_machine_destroy_status = LIB_STATUS_OK;
static lib_u32 app_myraidenii_test_machine_audio_frames;
static lib_u32 app_myraidenii_test_machine_audio_accepted;
static lib_u64 app_myraidenii_test_machine_audio_dropped;
static lib_u32 app_myraidenii_test_machine_audio_wait_count;
static lib_i32 app_myraidenii_test_machine_control_count;
static app_myraidenii_core_board_control app_myraidenii_test_machine_control_last;
static lib_bool app_myraidenii_test_machine_control_pressed;
static lib_u32 app_myraidenii_test_machine_queued_count;
static lib_u32 app_myraidenii_test_machine_queue_fail_at = LIB_UINT32_MAX;
static lib_key app_myraidenii_test_machine_queued_keys[17];
static lib_u64 app_myraidenii_test_machine_clock_ms;
static lib_u64 app_myraidenii_test_machine_guest_ticks;
static lib_u32 app_myraidenii_test_machine_slept_ms;
static lib_bool app_myraidenii_test_machine_clock_fails;

lib_status lib_base_clock_milliseconds(lib_u64 *out_milliseconds)
{
    if (out_milliseconds == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (app_myraidenii_test_machine_clock_fails) return LIB_STATUS_IO_ERROR;
    *out_milliseconds = app_myraidenii_test_machine_clock_ms;
    return LIB_STATUS_OK;
}

void lib_base_sync_sleep_milliseconds(lib_u32 milliseconds)
{
    app_myraidenii_test_machine_slept_ms += milliseconds;
    app_myraidenii_test_machine_clock_ms += milliseconds;
}

lib_status x86_core_base_machine_capture_time_observation(const x86_core_base_machine_context *machine,
    x86_core_base_machine_time_observation *observation)
{
    if (machine == LIB_NULL || observation == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *observation = (x86_core_base_machine_time_observation){
        .elapsed_ticks = app_myraidenii_test_machine_guest_ticks, .pacing_ticks_per_second = 16000000u,
        .pacing_time_available = LIB_TRUE };
    return LIB_STATUS_OK;
}

lib_status emulator_machine_enqueue_input(emulator_machine *machine, const kvm_types_input_event *event)
{
    if (machine == LIB_NULL || event == LIB_NULL || event->type != KVM_TYPES_EVENT_KEY ||
        event->data.key.pressed || app_myraidenii_test_machine_queued_count == app_myraidenii_test_machine_queue_fail_at) return LIB_STATUS_INVALID_STATE;
    if (app_myraidenii_test_machine_queued_count >= sizeof(app_myraidenii_test_machine_queued_keys) / sizeof(app_myraidenii_test_machine_queued_keys[0])) return LIB_STATUS_LIMIT_EXCEEDED;
    app_myraidenii_test_machine_queued_keys[app_myraidenii_test_machine_queued_count++] = event->data.key.key;
    return LIB_STATUS_OK;
}

lib_status app_myraidenii_core_board_set_control(app_myraidenii_core_board *board,
    app_myraidenii_core_board_control control, lib_bool pressed)
{
    if (board == LIB_NULL || control >= APP_MYRAIDENII_CORE_BOARD_CONTROL_COUNT)
        return LIB_STATUS_INVALID_ARGUMENT;
    ++app_myraidenii_test_machine_control_count;
    app_myraidenii_test_machine_control_last = control;
    app_myraidenii_test_machine_control_pressed = pressed;
    return LIB_STATUS_OK;
}

x86_core_base_machine_context *app_myraidenii_core_board_machine_get(app_myraidenii_core_board *board)
{
    return board == LIB_NULL ? LIB_NULL : (x86_core_base_machine_context *)(lib_uptr)2u;
}

lib_status app_myraidenii_core_board_pcm_copy(app_myraidenii_core_board *board,
    lib_i16 *out_samples, lib_u32 capacity, lib_u32 *out_frames, lib_u64 *out_dropped)
{
    if (board == LIB_NULL || out_samples == LIB_NULL || capacity == 0u ||
        out_frames == LIB_NULL || out_dropped == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (app_myraidenii_test_machine_audio_frames > capacity) app_myraidenii_test_machine_audio_frames = capacity;
    if (app_myraidenii_test_machine_audio_frames != 0u) out_samples[0u] = 7;
    *out_frames = app_myraidenii_test_machine_audio_frames;
    *out_dropped = app_myraidenii_test_machine_audio_dropped;
    app_myraidenii_test_machine_audio_dropped = 0u;
    app_myraidenii_test_machine_audio_frames = 0u;
    return LIB_STATUS_OK;
}

lib_status app_myraidenii_core_board_frame_copy(const app_myraidenii_core_board *board,
    lib_u32 *pixels, lib_size pixel_count)
{
    if (board == LIB_NULL || pixels == LIB_NULL ||
        pixel_count != APP_MYRAIDENII_CORE_GRAPHICS_FRAME_PIXELS) return LIB_STATUS_INVALID_ARGUMENT;
    if (app_myraidenii_test_machine_frame_status != LIB_STATUS_OK) return app_myraidenii_test_machine_frame_status;
    lib_memory_set(pixels, 0, pixel_count * sizeof(*pixels));
    pixels[0u] = 0x00112233u;
    pixels[APP_MYRAIDENII_CORE_GRAPHICS_FRAME_WIDTH - 1u] = 0x00445566u;
    pixels[(APP_MYRAIDENII_CORE_GRAPHICS_FRAME_HEIGHT - 1u) *
        APP_MYRAIDENII_CORE_GRAPHICS_FRAME_WIDTH] = 0x00778899u;
    pixels[APP_MYRAIDENII_CORE_GRAPHICS_FRAME_PIXELS - 1u] = 0x00aabbccu;
    pixels[17u * APP_MYRAIDENII_CORE_GRAPHICS_FRAME_WIDTH + 29u] = 0x00010203u;
    ++app_myraidenii_test_machine_frame_copy_count;
    return LIB_STATUS_OK;
}

lib_status app_myraidenii_core_board_video_observation_get(const app_myraidenii_core_board *board,
    app_myraidenii_core_board_video_observation *observation)
{
    if (board == LIB_NULL || observation == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (app_myraidenii_test_machine_video_status != LIB_STATUS_OK) return app_myraidenii_test_machine_video_status;
    *observation = (app_myraidenii_core_board_video_observation){ .vblank_events = app_myraidenii_test_machine_video_vblanks };
    return LIB_STATUS_OK;
}

lib_status x86_core_base_machine_reset(x86_core_base_machine_context *machine)
{
    if (machine == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    ++app_myraidenii_test_machine_reset_count;
    app_myraidenii_test_machine_guest_ticks = 0u;
    return LIB_STATUS_OK;
}

lib_status x86_core_base_machine_run(x86_core_base_machine_context *machine,
    x86_core_base_machine_run_budget budget, x86_core_base_machine_run_result *result)
{
    if (machine == LIB_NULL || result == LIB_NULL || budget.instructions != 4096u || budget.ticks != 0u)
        return LIB_STATUS_INVALID_ARGUMENT;
    ++app_myraidenii_test_machine_run_count;
    app_myraidenii_test_machine_guest_ticks += 160000u;
    *result = (x86_core_base_machine_run_result) { .reason = X86_CORE_BASE_MACHINE_STOP_BUDGET };
    return LIB_STATUS_OK;
}

lib_status x86_core_base_machine_request_stop(x86_core_base_machine_context *machine)
{
    if (machine == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    ++app_myraidenii_test_machine_stop_count;
    return LIB_STATUS_OK;
}

lib_status x86_core_base_machine_advance_to_next_deadline(x86_core_base_machine_context *machine,
    lib_u8 *out_advanced)
{
    if (machine == LIB_NULL || out_advanced == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_advanced = LIB_FALSE;
    return LIB_STATUS_OK;
}

lib_status lib_audio_pcm_stream_enqueue(lib_audio_pcm_stream *stream,
    const lib_i16 *samples, lib_u32 frame_count, lib_u32 *out_accepted)
{
    if (stream == LIB_NULL || out_accepted == LIB_NULL ||
        (samples == LIB_NULL && frame_count != 0u)) return LIB_STATUS_INVALID_ARGUMENT;
    *out_accepted = app_myraidenii_test_machine_audio_accepted > frame_count ? frame_count : app_myraidenii_test_machine_audio_accepted;
    return *out_accepted == frame_count ? LIB_STATUS_OK : LIB_STATUS_LIMIT_EXCEEDED;
}

lib_status lib_audio_pcm_stream_clear(lib_audio_pcm_stream *stream)
{
    if (stream == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    ++app_myraidenii_test_machine_stream_clear_count;
    return LIB_STATUS_OK;
}

lib_status lib_audio_pcm_stream_set_active(lib_audio_pcm_stream *stream, lib_bool active)
{
    if (stream == LIB_NULL || (active != LIB_FALSE && active != LIB_TRUE))
        return LIB_STATUS_INVALID_ARGUMENT;
    ++app_myraidenii_test_machine_stream_active_count;
    return LIB_STATUS_OK;
}

lib_status lib_audio_pcm_stream_wait_writable(lib_audio_pcm_stream *stream)
{
    ++app_myraidenii_test_machine_audio_wait_count;
    return stream == LIB_NULL ? LIB_STATUS_INVALID_ARGUMENT : LIB_STATUS_OK;
}

lib_status lib_audio_pcm_stream_cancel_wait(lib_audio_pcm_stream *stream)
{
    if (stream == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    ++app_myraidenii_test_machine_stream_cancel_count;
    return LIB_STATUS_OK;
}

lib_status lib_audio_pcm_stream_destroy(lib_audio_pcm_stream **stream)
{
    if (stream == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (app_myraidenii_test_machine_destroy_status != LIB_STATUS_OK) return app_myraidenii_test_machine_destroy_status;
    if (*stream != LIB_NULL) {
        ++app_myraidenii_test_machine_stream_destroy_count;
        *stream = LIB_NULL;
    }
    return LIB_STATUS_OK;
}

void lib_base_sync_yield(void)
{
}

static void app_myraidenii_test_machine_executor_callback(void *context)
{
    if (context != (void *)(lib_uptr)4u) return;
    ++app_myraidenii_test_machine_callback_count;
}

int main(void)
{
    app_myraidenii_machine_context *machine = LIB_NULL;
    emulator_machine_driver driver = {0};
    static kvm_types_window_frame_storage frame;
    lib_audio_pcm_stream *stream = (lib_audio_pcm_stream *)(lib_uptr)3u;
    lib_bool produced = LIB_FALSE;
    kvm_types_input_event event = {0};
    const struct {
        lib_key key;
        app_myraidenii_core_board_control control;
    } mappings[] = {
        {LIB_KEY_UP, APP_MYRAIDENII_CORE_BOARD_CONTROL_PLAYER_1_UP},
        {LIB_KEY_DOWN, APP_MYRAIDENII_CORE_BOARD_CONTROL_PLAYER_1_DOWN},
        {LIB_KEY_LEFT, APP_MYRAIDENII_CORE_BOARD_CONTROL_PLAYER_1_LEFT},
        {LIB_KEY_RIGHT, APP_MYRAIDENII_CORE_BOARD_CONTROL_PLAYER_1_RIGHT},
        {'Z', APP_MYRAIDENII_CORE_BOARD_CONTROL_PLAYER_1_BUTTON_1},
        {'X', APP_MYRAIDENII_CORE_BOARD_CONTROL_PLAYER_1_BUTTON_2},
        {'W', APP_MYRAIDENII_CORE_BOARD_CONTROL_PLAYER_2_UP},
        {'S', APP_MYRAIDENII_CORE_BOARD_CONTROL_PLAYER_2_DOWN},
        {'A', APP_MYRAIDENII_CORE_BOARD_CONTROL_PLAYER_2_LEFT},
        {'D', APP_MYRAIDENII_CORE_BOARD_CONTROL_PLAYER_2_RIGHT},
        {'J', APP_MYRAIDENII_CORE_BOARD_CONTROL_PLAYER_2_BUTTON_1},
        {'K', APP_MYRAIDENII_CORE_BOARD_CONTROL_PLAYER_2_BUTTON_2},
        {'1', APP_MYRAIDENII_CORE_BOARD_CONTROL_START_1},
        {'2', APP_MYRAIDENII_CORE_BOARD_CONTROL_START_2},
        {'5', APP_MYRAIDENII_CORE_BOARD_CONTROL_COIN_1},
        {'6', APP_MYRAIDENII_CORE_BOARD_CONTROL_COIN_2},
        {LIB_KEY_F2, APP_MYRAIDENII_CORE_BOARD_CONTROL_SERVICE}
    };
    const app_myraidenii_core_board *board = (const app_myraidenii_core_board *)(lib_uptr)1u;

    if (app_myraidenii_machine_release_inputs(LIB_NULL) ||
        !app_myraidenii_machine_release_inputs((emulator_machine *)(lib_uptr)5u) ||
        app_myraidenii_test_machine_queued_count != sizeof(mappings) / sizeof(mappings[0])) return 1;
    for (lib_u32 i = 0u; i < sizeof(mappings) / sizeof(mappings[0]); ++i)
        if (app_myraidenii_test_machine_queued_keys[i] != mappings[i].key) return 1;
    for (lib_u32 i = 0u; i < sizeof(mappings) / sizeof(mappings[0]); ++i) {
        app_myraidenii_test_machine_queued_count = 0u;
        app_myraidenii_test_machine_queue_fail_at = i;
        if (app_myraidenii_machine_release_inputs((emulator_machine *)(lib_uptr)5u) ||
            app_myraidenii_test_machine_queued_count != i) return 1;
    }
    app_myraidenii_test_machine_queue_fail_at = LIB_UINT32_MAX;

    if (app_myraidenii_machine_create(LIB_NULL, stream, &machine) != LIB_STATUS_INVALID_ARGUMENT ||
        app_myraidenii_machine_create((app_myraidenii_core_board *)board, LIB_NULL, &machine) != LIB_STATUS_OK ||
        app_myraidenii_machine_driver_get(machine, &driver) != LIB_STATUS_OK ||
        !driver.reset(driver.context) || !driver.run(driver.context) ||
        !driver.run(driver.context) || app_myraidenii_test_machine_slept_ms != 5u || app_myraidenii_test_machine_run_count != 1 ||
        !driver.run(driver.context) || app_myraidenii_test_machine_slept_ms != 10u || app_myraidenii_test_machine_run_count != 1 ||
        !driver.run(driver.context) || app_myraidenii_test_machine_run_count != 2) return 1;
    driver.set_heartbeat(driver.context, LIB_FALSE);
    app_myraidenii_test_machine_clock_ms += 1000u;
    driver.set_heartbeat(driver.context, LIB_TRUE);
    if (!driver.run(driver.context) || app_myraidenii_test_machine_run_count != 3 || app_myraidenii_test_machine_slept_ms != 10u) return 1;
    driver.request_wake(driver.context);
    if (!driver.run(driver.context) || app_myraidenii_test_machine_run_count != 3 || app_myraidenii_test_machine_slept_ms != 10u ||
        !driver.run(driver.context) || app_myraidenii_test_machine_slept_ms != 15u) return 1;
    app_myraidenii_test_machine_clock_ms += 200u;
    if (!driver.run(driver.context) || app_myraidenii_test_machine_run_count != 4 || app_myraidenii_test_machine_slept_ms != 15u) return 1;
    driver.request_stop(driver.context);
    if (!driver.run(driver.context) || app_myraidenii_test_machine_run_count != 4 || !driver.reset(driver.context)) return 1;
    app_myraidenii_test_machine_clock_fails = LIB_TRUE;
    if (driver.run(driver.context)) return 1;
    app_myraidenii_test_machine_clock_fails = LIB_FALSE;
    if (app_myraidenii_machine_destroy(&machine) != LIB_STATUS_OK) return 1;
    app_myraidenii_test_machine_reset_count = app_myraidenii_test_machine_run_count = app_myraidenii_test_machine_stop_count = 0;
    if (app_myraidenii_machine_create((app_myraidenii_core_board *)board, stream, &machine) != LIB_STATUS_OK ||
        app_myraidenii_machine_driver_get(machine, &driver) != LIB_STATUS_OK ||
        driver.context != machine || driver.reset == LIB_NULL || driver.run == LIB_NULL ||
        driver.request_stop == LIB_NULL || driver.request_wake == LIB_NULL ||
        driver.set_heartbeat == LIB_NULL || driver.set_executor_callback == LIB_NULL ||
        driver.deliver_input == LIB_NULL || driver.copy_frame == LIB_NULL) return 1;
    driver.set_executor_callback(driver.context, app_myraidenii_test_machine_executor_callback, (void *)(lib_uptr)4u);
    if (driver.reset(driver.context) == LIB_FALSE || app_myraidenii_test_machine_reset_count != 1 || app_myraidenii_test_machine_stream_clear_count != 1 ||
        driver.run(driver.context) == LIB_FALSE || app_myraidenii_test_machine_run_count != 1 || app_myraidenii_test_machine_callback_count != 2 ||
        driver.copy_frame(driver.context, &frame, &produced) != LIB_STATUS_OK ||
        produced == LIB_FALSE || frame.frame.graphics == LIB_NULL ||
        frame.frame.graphics->width != APP_MYRAIDENII_CORE_GRAPHICS_FRAME_HEIGHT ||
        frame.frame.graphics->height != APP_MYRAIDENII_CORE_GRAPHICS_FRAME_WIDTH ||
        frame.frame.graphics->stride != APP_MYRAIDENII_CORE_GRAPHICS_FRAME_HEIGHT ||
        frame.frame.graphics->pixels[0u] != 0x00445566u ||
        frame.frame.graphics->pixels[APP_MYRAIDENII_CORE_GRAPHICS_FRAME_HEIGHT - 1u] != 0x00aabbccu ||
        frame.frame.graphics->pixels[(APP_MYRAIDENII_CORE_GRAPHICS_FRAME_WIDTH - 1u) *
            APP_MYRAIDENII_CORE_GRAPHICS_FRAME_HEIGHT] != 0x00112233u ||
        frame.frame.graphics->pixels[APP_MYRAIDENII_CORE_GRAPHICS_FRAME_PIXELS - 1u] != 0x00778899u ||
        frame.frame.graphics->pixels[(APP_MYRAIDENII_CORE_GRAPHICS_FRAME_WIDTH - 1u - 29u) *
            APP_MYRAIDENII_CORE_GRAPHICS_FRAME_HEIGHT + 17u] != 0x00010203u ||
        app_myraidenii_test_machine_frame_copy_count != 1 || frame.frame.sequence != 1u) return 1;
    if (driver.copy_frame(driver.context, &frame, &produced) != LIB_STATUS_OK ||
        produced != LIB_FALSE || app_myraidenii_test_machine_frame_copy_count != 1) return 1;
    app_myraidenii_test_machine_video_status = LIB_STATUS_IO_ERROR;
    if (driver.copy_frame(driver.context, &frame, &produced) != LIB_STATUS_IO_ERROR ||
        produced != LIB_FALSE || app_myraidenii_test_machine_frame_copy_count != 1) return 1;
    app_myraidenii_test_machine_video_status = LIB_STATUS_OK;
    ++app_myraidenii_test_machine_video_vblanks;
    app_myraidenii_test_machine_frame_status = LIB_STATUS_IO_ERROR;
    if (driver.copy_frame(driver.context, &frame, &produced) != LIB_STATUS_IO_ERROR ||
        produced != LIB_FALSE || frame.frame.sequence != 1u ||
        frame.frame.graphics->pixels[0u] != 0x00445566u) return 1;
    app_myraidenii_test_machine_frame_status = LIB_STATUS_OK;
    if (driver.copy_frame(driver.context, &frame, &produced) != LIB_STATUS_OK ||
        produced != LIB_TRUE || app_myraidenii_test_machine_frame_copy_count != 2 || frame.frame.sequence != 2u ||
        driver.copy_frame(driver.context, &frame, &produced) != LIB_STATUS_OK ||
        produced != LIB_FALSE || app_myraidenii_test_machine_frame_copy_count != 2) return 1;
    if (driver.reset(driver.context) == LIB_FALSE ||
        driver.copy_frame(driver.context, &frame, &produced) != LIB_STATUS_OK ||
        produced != LIB_TRUE || app_myraidenii_test_machine_frame_copy_count != 3 || frame.frame.sequence != 3u) return 1;
    event.type = KVM_TYPES_EVENT_KEY;
    for (lib_size index = 0u; index < sizeof(mappings) / sizeof(mappings[0]); ++index) {
        event.data.key.key = mappings[index].key;
        event.data.key.pressed = LIB_TRUE;
        driver.deliver_input(driver.context, &event);
        if (app_myraidenii_test_machine_control_count != (lib_i32)(index * 2u + 1u) || app_myraidenii_test_machine_control_last != mappings[index].control ||
            app_myraidenii_test_machine_control_pressed != LIB_TRUE) return 1;
        event.data.key.pressed = LIB_FALSE;
        driver.deliver_input(driver.context, &event);
        if (app_myraidenii_test_machine_control_count != (lib_i32)(index * 2u + 2u) || app_myraidenii_test_machine_control_last != mappings[index].control ||
            app_myraidenii_test_machine_control_pressed != LIB_FALSE) return 1;
    }
    event.data.key.key = 'Q';
    driver.deliver_input(driver.context, &event);
    event.type = KVM_TYPES_EVENT_INPUT_RESET;
    driver.deliver_input(driver.context, &event);
    event.type = KVM_TYPES_EVENT_SOURCE_RETIRED;
    driver.deliver_input(driver.context, &event);
    if (app_myraidenii_test_machine_control_count != (lib_i32)(2u * sizeof(mappings) / sizeof(mappings[0]))) return 1;
    driver.set_heartbeat(driver.context, LIB_FALSE);
    driver.set_heartbeat(driver.context, LIB_TRUE);
    app_myraidenii_test_machine_audio_frames = 1u;
    app_myraidenii_test_machine_audio_accepted = 0u;
    driver.request_wake(driver.context);
    if (driver.run(driver.context) == LIB_FALSE || app_myraidenii_test_machine_run_count != 2 || app_myraidenii_test_machine_callback_count != 3)
        return 1;
    app_myraidenii_test_machine_audio_accepted = 1u;
    if (driver.run(driver.context) == LIB_FALSE || app_myraidenii_test_machine_run_count != 3 || app_myraidenii_test_machine_callback_count != 5)
        return 1;
    app_myraidenii_test_machine_audio_dropped = 1u;
    if (driver.run(driver.context) != LIB_FALSE || app_myraidenii_test_machine_audio_wait_count != 0u)
        return 1;
    driver.request_stop(driver.context);
    if (app_myraidenii_test_machine_stream_clear_count != 3 || app_myraidenii_test_machine_stream_active_count != 2 || app_myraidenii_test_machine_stop_count != 1 ||
        app_myraidenii_test_machine_stream_cancel_count != 2) return 1;
    app_myraidenii_test_machine_destroy_status = LIB_STATUS_IO_ERROR;
    if (app_myraidenii_machine_destroy(&machine) != LIB_STATUS_IO_ERROR || machine == LIB_NULL)
        return 1;
    app_myraidenii_test_machine_destroy_status = LIB_STATUS_OK;
    if (app_myraidenii_machine_destroy(&machine) != LIB_STATUS_OK ||
        machine != LIB_NULL || app_myraidenii_test_machine_stream_destroy_count != 1) return 1;
    return 0;
}
