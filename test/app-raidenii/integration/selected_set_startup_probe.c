#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/file_interface.h"
#include "lib/types/input_interface.h"
#include "app-raidenii/core/board_interface.h"
#include "lib/audio/pcm/stream_interface.h"
#include "app-raidenii/machine/configuration_interface.h"
#include "app-raidenii/machine/driver_interface.h"
#include "x86-core-base/machine/machine_interface.h"

#define APP_RAIDENII_TEST_INTEGRATION_STARTUP_DEFAULT_INSTRUCTION_BUDGET 2000000u
#define APP_RAIDENII_TEST_INTEGRATION_STARTUP_MAXIMUM_INSTRUCTION_BUDGET 100000000u
#define APP_RAIDENII_TEST_INTEGRATION_STARTUP_FRAME_SAMPLE_COUNT 4u
#define APP_RAIDENII_TEST_INTEGRATION_STARTUP_COIN_PRESS_VBLANK 300u
#define APP_RAIDENII_TEST_INTEGRATION_STARTUP_COIN_RELEASE_VBLANK 330u
#define APP_RAIDENII_TEST_INTEGRATION_STARTUP_START_PRESS_VBLANK 360u
#define APP_RAIDENII_TEST_INTEGRATION_STARTUP_START_RELEASE_VBLANK 390u

typedef enum app_raidenii_test_integration_startup_control_mode {
    APP_RAIDENII_TEST_INTEGRATION_STARTUP_CONTROL_NONE,
    APP_RAIDENII_TEST_INTEGRATION_STARTUP_CONTROL_HELD,
    APP_RAIDENII_TEST_INTEGRATION_STARTUP_CONTROL_PULSE,
    APP_RAIDENII_TEST_INTEGRATION_STARTUP_CONTROL_SEQUENCE,
    APP_RAIDENII_TEST_INTEGRATION_STARTUP_CONTROL_FRAME_SEQUENCE
} app_raidenii_test_integration_startup_control_mode;

typedef struct app_raidenii_test_integration_startup_frame_sample {
    lib_u64 executed;
    lib_u64 digest;
    lib_u64 nonblack;
    lib_u8 sound_command_0;
    lib_u8 sound_command_1;
    lib_bool sound_interrupt_pending;
} app_raidenii_test_integration_startup_frame_sample;

static lib_bool app_raidenii_test_integration_startup_parse_arguments(lib_i32 argument_count, char **arguments,
    app_raidenii_test_integration_startup_control_mode *out_control_mode, lib_u64 *out_instruction_budget)
{
    static const char budget_prefix[] = "--instruction-budget=";
    app_raidenii_test_integration_startup_control_mode control_mode = APP_RAIDENII_TEST_INTEGRATION_STARTUP_CONTROL_NONE;
    lib_bool budget_seen = LIB_FALSE;
    lib_u64 instruction_budget = APP_RAIDENII_TEST_INTEGRATION_STARTUP_DEFAULT_INSTRUCTION_BUDGET;

    if (arguments == LIB_NULL || out_control_mode == LIB_NULL ||
        out_instruction_budget == LIB_NULL || argument_count < 13 || argument_count > 15)
        return LIB_FALSE;
    for (lib_i32 index = 13; index < argument_count; ++index) {
        const char *argument = arguments[index];

        if (argument == LIB_NULL) return LIB_FALSE;
        if (lib_text_compare(argument, "--coin-start-held") == 0) {
            if (control_mode != APP_RAIDENII_TEST_INTEGRATION_STARTUP_CONTROL_NONE) return LIB_FALSE;
            control_mode = APP_RAIDENII_TEST_INTEGRATION_STARTUP_CONTROL_HELD;
        } else if (lib_text_compare(argument, "--coin-start-pulse") == 0) {
            if (control_mode != APP_RAIDENII_TEST_INTEGRATION_STARTUP_CONTROL_NONE) return LIB_FALSE;
            control_mode = APP_RAIDENII_TEST_INTEGRATION_STARTUP_CONTROL_PULSE;
        } else if (lib_text_compare(argument, "--coin-start-sequence") == 0) {
            if (control_mode != APP_RAIDENII_TEST_INTEGRATION_STARTUP_CONTROL_NONE) return LIB_FALSE;
            control_mode = APP_RAIDENII_TEST_INTEGRATION_STARTUP_CONTROL_SEQUENCE;
        } else if (lib_text_compare(argument, "--coin-start-frame-sequence") == 0) {
            if (control_mode != APP_RAIDENII_TEST_INTEGRATION_STARTUP_CONTROL_NONE) return LIB_FALSE;
            control_mode = APP_RAIDENII_TEST_INTEGRATION_STARTUP_CONTROL_FRAME_SEQUENCE;
        } else {
            lib_size prefix_length = sizeof(budget_prefix) - 1u;
            lib_u64 value = 0u;

            if (budget_seen || lib_memory_compare(argument, budget_prefix, prefix_length) != 0 ||
                argument[prefix_length] == '\0') return LIB_FALSE;
            for (const char *digit = argument + prefix_length; *digit != '\0'; ++digit) {
                if (*digit < '0' || *digit > '9' ||
                    value > (APP_RAIDENII_TEST_INTEGRATION_STARTUP_MAXIMUM_INSTRUCTION_BUDGET -
                        (lib_u64)(*digit - '0')) / 10u)
                    return LIB_FALSE;
                value = value * 10u + (lib_u64)(*digit - '0');
            }
            if (value < APP_RAIDENII_TEST_INTEGRATION_STARTUP_DEFAULT_INSTRUCTION_BUDGET) return LIB_FALSE;
            instruction_budget = value;
            budget_seen = LIB_TRUE;
        }
    }
    *out_control_mode = control_mode;
    *out_instruction_budget = instruction_budget;
    return LIB_TRUE;
}

static lib_status app_raidenii_test_integration_startup_set_control(const emulator_machine_driver *driver,
    lib_key key, lib_bool pressed)
{
    kvm_types_input_event event = {0};

    if (driver == LIB_NULL || driver->context == LIB_NULL ||
        driver->deliver_input == LIB_NULL) return LIB_STATUS_INVALID_STATE;
    event.type = KVM_TYPES_EVENT_KEY;
    event.data.key.key = key;
    event.data.key.pressed = pressed;
    driver->deliver_input(driver->context, &event);
    return LIB_STATUS_OK;
}

static lib_status app_raidenii_test_integration_startup_set_coin_start(const emulator_machine_driver *driver,
    lib_bool pressed)
{
    lib_status status = app_raidenii_test_integration_startup_set_control(driver, '5', pressed);

    return status == LIB_STATUS_OK ?
        app_raidenii_test_integration_startup_set_control(driver, '1', pressed) : status;
}

static void app_raidenii_test_integration_startup_frame_observe(const lib_u32 *pixels, lib_size pixel_count,
    lib_u64 *out_digest, lib_u64 *out_nonblack)
{
    lib_u64 digest = 1469598103934665603ull;
    lib_u64 nonblack = 0u;
    lib_size index;

    for (index = 0u; index < pixel_count; ++index) {
        digest ^= pixels[index];
        digest *= 1099511628211ull;
        if (pixels[index] != 0u) ++nonblack;
    }
    *out_digest = digest;
    *out_nonblack = nonblack;
}

static lib_status app_raidenii_test_integration_startup_frame_sample_capture(
    const app_raidenii_core_board *board, lib_u32 *pixels, lib_u64 executed,
    app_raidenii_test_integration_startup_frame_sample *out_sample)
{
    lib_status status;

    if (board == LIB_NULL || pixels == LIB_NULL || out_sample == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    status = app_raidenii_core_board_frame_copy(board, pixels,
        APP_RAIDENII_CORE_GRAPHICS_FRAME_PIXELS);
    if (status != LIB_STATUS_OK) return status;
    out_sample->executed = executed;
    app_raidenii_test_integration_startup_frame_observe(pixels, APP_RAIDENII_CORE_GRAPHICS_FRAME_PIXELS,
        &out_sample->digest, &out_sample->nonblack);
    status = app_raidenii_core_board_sound_command_get(board, 0u, &out_sample->sound_command_0);
    if (status != LIB_STATUS_OK) return status;
    status = app_raidenii_core_board_sound_command_get(board, 1u, &out_sample->sound_command_1);
    if (status != LIB_STATUS_OK) return status;
    return app_raidenii_core_board_sound_interrupt_is_pending(board,
        &out_sample->sound_interrupt_pending);
}

static void app_raidenii_test_integration_startup_pcm_observe(const lib_i16 *samples, lib_u32 frame_count,
    lib_u64 *out_digest, lib_u64 *out_nonzero)
{
    lib_u64 digest = *out_digest;
    lib_u64 nonzero = *out_nonzero;

    for (lib_u32 index = 0u; index < frame_count; ++index) {
        const lib_u16 left = (lib_u16)samples[index *
            APP_RAIDENII_CORE_AUDIO_PCM_CHANNELS];
        const lib_u16 right = (lib_u16)samples[index *
            APP_RAIDENII_CORE_AUDIO_PCM_CHANNELS + 1u];

        digest ^= left;
        digest *= 1099511628211ull;
        digest ^= right;
        digest *= 1099511628211ull;
        if (left != 0u || right != 0u) ++nonzero;
    }
    *out_digest = digest;
    *out_nonzero = nonzero;
}

int main(int argument_count, char **arguments)
{
    const char *image_paths[APP_RAIDENII_MACHINE_IMAGE_COUNT];
    app_raidenii_machine_images *images = LIB_NULL;
    app_raidenii_core_board_config config;
    app_raidenii_core_board *board = LIB_NULL;
    app_raidenii_machine_context *machine_adapter = LIB_NULL;
    emulator_machine_driver driver = {0};
    x86_core_base_machine_context *machine;
    lib_u32 *pixels = LIB_NULL;
    lib_u64 instruction_budget;
    lib_u64 remaining;
    lib_u64 next_frame_sample;
    x86_core_base_machine_run_result result = {0};
    lib_status status;
    lib_bool terminal_fault = LIB_FALSE;
    lib_u64 frame_digest = 0u;
    lib_u64 nonblack_pixels = 0u;
    lib_u64 pcm_digest = 1469598103934665603ull;
    lib_u64 nonzero_pcm_frames = 0u;
    lib_u64 dropped_pcm_frames = 0u;
    lib_u32 pcm_frames = 0u;
    app_raidenii_core_board_sound_observation sound_observation = {0};
    app_raidenii_core_board_input_observation input_observation = {0};
    app_raidenii_core_board_input_observation coin_window_before = {0};
    app_raidenii_core_board_input_observation coin_window_after = {0};
    app_raidenii_core_board_input_observation start_window_before = {0};
    app_raidenii_core_board_input_observation start_window_after = {0};
    app_raidenii_core_board_video_observation video_observation = {0};
    app_raidenii_core_board_sprite_protection_observation sprite_protection_observation = {0};
    app_raidenii_core_board_provider_failure_observation board_provider_failure = {0};
    app_raidenii_core_cop_provider_failure_observation cop_provider_failure = {0};
    app_raidenii_test_integration_startup_control_mode control_mode;
    lib_bool coin_pressed = LIB_FALSE;
    lib_bool coin_released = LIB_FALSE;
    lib_bool start_pressed = LIB_FALSE;
    lib_bool start_released = LIB_FALSE;
    lib_bool coin_window_observed = LIB_FALSE;
    lib_bool start_window_observed = LIB_FALSE;
    lib_u64 pulse_press_at;
    lib_u64 pulse_release_at;
    lib_u64 start_press_at;
    lib_u64 start_release_at;
    const char *control_time_unit;
    app_raidenii_test_integration_startup_frame_sample frame_samples[APP_RAIDENII_TEST_INTEGRATION_STARTUP_FRAME_SAMPLE_COUNT] = {0};
    lib_u8 frame_sample_count = 0u;
    lib_u8 frame_transition_count = 0u;
    int exit_code = 1;

    if (!app_raidenii_test_integration_startup_parse_arguments(argument_count, arguments, &control_mode,
            &instruction_budget)) {
        lib_c_printf("MYRAIDENII:STARTUP-PROBE:USAGE\n");
        return 2;
    }
    remaining = instruction_budget;
    pulse_press_at = instruction_budget / 4u;
    pulse_release_at = instruction_budget / 2u;
    start_press_at = instruction_budget * 3u / 5u;
    start_release_at = instruction_budget * 13u / 20u;
    control_time_unit = "instructions";
    if (control_mode == APP_RAIDENII_TEST_INTEGRATION_STARTUP_CONTROL_FRAME_SEQUENCE) {
        pulse_press_at = APP_RAIDENII_TEST_INTEGRATION_STARTUP_COIN_PRESS_VBLANK;
        pulse_release_at = APP_RAIDENII_TEST_INTEGRATION_STARTUP_COIN_RELEASE_VBLANK;
        start_press_at = APP_RAIDENII_TEST_INTEGRATION_STARTUP_START_PRESS_VBLANK;
        start_release_at = APP_RAIDENII_TEST_INTEGRATION_STARTUP_START_RELEASE_VBLANK;
        control_time_unit = "vblank";
    }
    for (lib_size index = 0u; index < APP_RAIDENII_MACHINE_IMAGE_COUNT; ++index)
        image_paths[index] = arguments[index + 1u];
    status = app_raidenii_machine_images_load(".\\", image_paths, &images);
    if (status == LIB_STATUS_OK) {
        status = app_raidenii_machine_images_board_config(images, &config);
        if (status == LIB_STATUS_OK)
            status = app_raidenii_core_board_create(&config, &board);
    }
    if (status == LIB_STATUS_OK)
        status = app_raidenii_machine_create(board, LIB_NULL, &machine_adapter);
    if (status == LIB_STATUS_OK)
        status = app_raidenii_machine_driver_get(machine_adapter, &driver);
    if (status == LIB_STATUS_OK && control_mode == APP_RAIDENII_TEST_INTEGRATION_STARTUP_CONTROL_HELD)
        status = app_raidenii_test_integration_startup_set_coin_start(&driver, LIB_TRUE);
    machine = app_raidenii_core_board_machine_get(board);
    if (status == LIB_STATUS_OK) {
        pixels = lib_allocate(APP_RAIDENII_CORE_GRAPHICS_FRAME_PIXELS * sizeof(*pixels));
        if (pixels == LIB_NULL) status = LIB_STATUS_NO_MEMORY;
    }
    next_frame_sample = instruction_budget / APP_RAIDENII_TEST_INTEGRATION_STARTUP_FRAME_SAMPLE_COUNT;
    while (status == LIB_STATUS_OK && remaining != 0u) {
        const lib_u64 executed = instruction_budget - remaining;
        const lib_u64 quantum = remaining < 4096u ? remaining : 4096u;
        lib_u64 control_time = executed;

        if (control_mode == APP_RAIDENII_TEST_INTEGRATION_STARTUP_CONTROL_FRAME_SEQUENCE) {
            status = app_raidenii_core_board_video_observation_get(board, &video_observation);
            if (status != LIB_STATUS_OK) break;
            control_time = video_observation.vblank_events;
        }

        if (control_mode == APP_RAIDENII_TEST_INTEGRATION_STARTUP_CONTROL_PULSE && !coin_pressed &&
            executed >= pulse_press_at) {
            status = app_raidenii_test_integration_startup_set_coin_start(&driver, LIB_TRUE);
            coin_pressed = status == LIB_STATUS_OK;
            start_pressed = coin_pressed;
        }
        if (status == LIB_STATUS_OK && control_mode == APP_RAIDENII_TEST_INTEGRATION_STARTUP_CONTROL_PULSE &&
            coin_pressed && !coin_released && executed >= pulse_release_at) {
            status = app_raidenii_test_integration_startup_set_coin_start(&driver, LIB_FALSE);
            coin_released = status == LIB_STATUS_OK;
            start_released = coin_released;
        }
        if (status == LIB_STATUS_OK &&
            (control_mode == APP_RAIDENII_TEST_INTEGRATION_STARTUP_CONTROL_SEQUENCE ||
             control_mode == APP_RAIDENII_TEST_INTEGRATION_STARTUP_CONTROL_FRAME_SEQUENCE) &&
            !coin_pressed && control_time >= pulse_press_at) {
            status = app_raidenii_core_board_input_observation_get(board, &coin_window_before);
            if (status == LIB_STATUS_OK) {
                status = app_raidenii_test_integration_startup_set_control(&driver, '5', LIB_TRUE);
                coin_pressed = status == LIB_STATUS_OK;
            }
        }
        if (status == LIB_STATUS_OK &&
            (control_mode == APP_RAIDENII_TEST_INTEGRATION_STARTUP_CONTROL_SEQUENCE ||
             control_mode == APP_RAIDENII_TEST_INTEGRATION_STARTUP_CONTROL_FRAME_SEQUENCE) &&
            coin_pressed && !coin_released && control_time >= pulse_release_at) {
            status = app_raidenii_core_board_input_observation_get(board, &coin_window_after);
            if (status == LIB_STATUS_OK) {
                coin_window_observed = LIB_TRUE;
                status = app_raidenii_test_integration_startup_set_control(&driver, '5', LIB_FALSE);
                coin_released = status == LIB_STATUS_OK;
            }
        }
        if (status == LIB_STATUS_OK &&
            (control_mode == APP_RAIDENII_TEST_INTEGRATION_STARTUP_CONTROL_SEQUENCE ||
             control_mode == APP_RAIDENII_TEST_INTEGRATION_STARTUP_CONTROL_FRAME_SEQUENCE) &&
            coin_released && !start_pressed && control_time >= start_press_at) {
            status = app_raidenii_core_board_input_observation_get(board, &start_window_before);
            if (status == LIB_STATUS_OK) {
                status = app_raidenii_test_integration_startup_set_control(&driver, '1', LIB_TRUE);
                start_pressed = status == LIB_STATUS_OK;
            }
        }
        if (status == LIB_STATUS_OK &&
            (control_mode == APP_RAIDENII_TEST_INTEGRATION_STARTUP_CONTROL_SEQUENCE ||
             control_mode == APP_RAIDENII_TEST_INTEGRATION_STARTUP_CONTROL_FRAME_SEQUENCE) &&
            start_pressed && !start_released && control_time >= start_release_at) {
            status = app_raidenii_core_board_input_observation_get(board, &start_window_after);
            if (status == LIB_STATUS_OK) {
                start_window_observed = LIB_TRUE;
                status = app_raidenii_test_integration_startup_set_control(&driver, '1', LIB_FALSE);
                start_released = status == LIB_STATUS_OK;
            }
        }
        if (status != LIB_STATUS_OK) break;
        status = x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){quantum, 0u},
            &result);
        terminal_fault = status == LIB_STATUS_INTERNAL_ERROR &&
            result.reason == X86_CORE_BASE_MACHINE_STOP_FAULT;
        if (!terminal_fault && status != LIB_STATUS_OK) break;
        if (result.executed > quantum) {
            status = LIB_STATUS_INTERNAL_ERROR;
            break;
        }
        remaining -= result.executed;
        if (terminal_fault || result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET) break;
        if (result.executed == 0u) {
            status = LIB_STATUS_INTERNAL_ERROR;
            break;
        }
        while (frame_sample_count < APP_RAIDENII_TEST_INTEGRATION_STARTUP_FRAME_SAMPLE_COUNT &&
            instruction_budget - remaining >= next_frame_sample) {
            status = app_raidenii_test_integration_startup_frame_sample_capture(board, pixels,
                instruction_budget - remaining, &frame_samples[frame_sample_count]);
            if (status != LIB_STATUS_OK) break;
            ++frame_sample_count;
            next_frame_sample = frame_sample_count == APP_RAIDENII_TEST_INTEGRATION_STARTUP_FRAME_SAMPLE_COUNT ?
                instruction_budget : instruction_budget * (frame_sample_count + 1u) /
                    APP_RAIDENII_TEST_INTEGRATION_STARTUP_FRAME_SAMPLE_COUNT;
        }
    }
    /* A default startup run must reach its checkpoint. Optional diagnostic
     * modes may stop early to report a control or execution boundary. */
    if (status == LIB_STATUS_OK && argument_count == 13 && remaining != 0u) {
        lib_c_printf("MYRAIDENII:STARTUP-PROBE:EARLY reason=%u remaining=%llu\n",
            (lib_u32)result.reason, (unsigned long long)remaining);
        status = LIB_STATUS_INTERNAL_ERROR;
    }
    if (status == LIB_STATUS_OK || terminal_fault) {
        if (frame_sample_count == 0u) {
            status = app_raidenii_test_integration_startup_frame_sample_capture(board, pixels,
                instruction_budget - remaining, &frame_samples[frame_sample_count]);
            if (status == LIB_STATUS_OK) ++frame_sample_count;
        }
        if (status == LIB_STATUS_OK)
            frame_digest = frame_samples[frame_sample_count - 1u].digest;
        if (status == LIB_STATUS_OK)
            nonblack_pixels = frame_samples[frame_sample_count - 1u].nonblack;
    }
    if (status == LIB_STATUS_OK || terminal_fault) {
        lib_i16 samples[LIB_AUDIO_PCM_STREAM_MAX_FRAMES_PER_SUBMISSION *
            APP_RAIDENII_CORE_AUDIO_PCM_CHANNELS];
        lib_u32 frames;
        lib_u64 dropped;

        /* The board is quiescent. Read the complete pending audio without
         * depending on the sound device's private queue capacity. */
        do {
            status = app_raidenii_core_board_pcm_copy(board, samples,
                LIB_AUDIO_PCM_STREAM_MAX_FRAMES_PER_SUBMISSION, &frames, &dropped);
            if (status != LIB_STATUS_OK) break;
            app_raidenii_test_integration_startup_pcm_observe(samples, frames, &pcm_digest, &nonzero_pcm_frames);
            pcm_frames += frames;
            dropped_pcm_frames += dropped;
        } while (frames == LIB_AUDIO_PCM_STREAM_MAX_FRAMES_PER_SUBMISSION);
        if (status == LIB_STATUS_OK)
            status = app_raidenii_core_board_sound_observation_get(board,
                &sound_observation);
        if (status == LIB_STATUS_OK)
            status = app_raidenii_core_board_input_observation_get(board,
                &input_observation);
        if (status == LIB_STATUS_OK)
            status = app_raidenii_core_board_video_observation_get(board,
                &video_observation);
        if (status == LIB_STATUS_OK)
            status = app_raidenii_core_board_sprite_protection_observation_get(board,
                &sprite_protection_observation);
        if (status == LIB_STATUS_OK)
            status = app_raidenii_core_board_provider_failure_get(board,
                &board_provider_failure);
        if (status == LIB_STATUS_OK)
            status = app_raidenii_core_board_cop_provider_failure_get(board,
                &cop_provider_failure);
    }
    if (status == LIB_STATUS_OK || terminal_fault) {
        for (lib_u8 index = 1u; index < frame_sample_count; ++index) {
            if (frame_samples[index].digest != frame_samples[index - 1u].digest ||
                frame_samples[index].nonblack != frame_samples[index - 1u].nonblack) {
                ++frame_transition_count;
            }
        }

        lib_c_printf("MYRAIDENII:STARTUP-PROBE:%s reason=%u "
            "input-route=machine-driver coin-start-mode=%u input-time-unit=%s "
            "coin-press-at=%llu coin-release-at=%llu "
            "start-press-at=%llu start-release-at=%llu coin-pressed=%u coin-released=%u "
            "start-pressed=%u start-released=%u instruction-budget=%llu "
            "executed=%llu ticks=%llu frame-width=%u frame-height=%u nonblack=%llu "
            "frame-digest=%016llx frame-samples=%u frame-transitions=%u "
            "pcm-frames=%u pcm-dropped=%llu pcm-nonzero=%llu "
            "pcm-digest=%016llx sound-command-0-reads=%llu sound-command-1-reads=%llu "
            "sound-unsupported-category=%u "
            "sound-command-acknowledgements=%llu sound-interrupt-accepts=%llu "
            "ym-address-writes=%llu ym-data-writes=%llu "
            "oki-1-writes=%llu oki-2-writes=%llu oki-1-commands=%llu "
            "oki-2-commands=%llu oki-1-selections=%llu oki-2-selections=%llu "
            "oki-1-stops=%llu oki-2-stops=%llu oki-1-rejected=%llu "
            "oki-2-rejected=%llu oki-1-ignored=%llu oki-2-ignored=%llu "
            "oki-1-voice-starts=%llu oki-2-voice-starts=%llu pcm-nonzero-generated=%llu "
            "input-dip-reads=%llu input-player-reads=%llu input-system-reads=%llu "
            "input-coin-reads=%llu coin-window-observed=%u "
            "coin-window-dip-reads=%llu coin-window-player-reads=%llu "
            "coin-window-system-reads=%llu coin-window-coin-reads=%llu "
            "start-window-observed=%u start-window-dip-reads=%llu "
            "start-window-player-reads=%llu start-window-system-reads=%llu "
            "start-window-coin-reads=%llu "
            "video-vblanks=%llu video-crtc-writes=%llu video-sprite-flag-writes=%llu "
            "video-sprite-latches=%llu video-palette-commits=%llu video-tilemap-commits=%llu "
            "sprite-protection-services=%llu sprite-protection-accepted=%llu "
            "sprite-protection-rejected=%llu board-provider-failure=%u "
            "board-provider-status=%u board-provider-access=%u cop-provider-failure=%u "
            "cop-provider-role=%u cop-command-admission=%u cop-provider-status=%u "
            "cop-provider-access=%u\n",
            terminal_fault ? "FAULT" : "OK", (lib_u32)result.reason,
            (lib_u32)control_mode, control_time_unit, (unsigned long long)pulse_press_at,
            (unsigned long long)pulse_release_at, (unsigned long long)start_press_at,
            (unsigned long long)start_release_at, (lib_u32)coin_pressed,
            (lib_u32)coin_released, (lib_u32)start_pressed, (lib_u32)start_released,
            (unsigned long long)instruction_budget,
            (unsigned long long)(instruction_budget - remaining),
            (unsigned long long)result.elapsed_ticks, APP_RAIDENII_CORE_GRAPHICS_FRAME_WIDTH,
            APP_RAIDENII_CORE_GRAPHICS_FRAME_HEIGHT, (unsigned long long)nonblack_pixels,
            (unsigned long long)frame_digest, frame_sample_count, frame_transition_count, pcm_frames,
            (unsigned long long)dropped_pcm_frames,
            (unsigned long long)nonzero_pcm_frames, (unsigned long long)pcm_digest,
            (unsigned long long)sound_observation.transport_command_reads[0u],
            (unsigned long long)sound_observation.transport_command_reads[1u],
            (lib_u32)sound_observation.unsupported_category,
            (unsigned long long)sound_observation.transport_command_acknowledgements,
            (unsigned long long)sound_observation.transport_interrupt_accepts,
            (unsigned long long)sound_observation.ym_address_writes,
            (unsigned long long)sound_observation.ym_data_writes,
            (unsigned long long)sound_observation.oki_writes[0u],
            (unsigned long long)sound_observation.oki_writes[1u],
            (unsigned long long)sound_observation.oki_sample_commands[0u],
            (unsigned long long)sound_observation.oki_sample_commands[1u],
            (unsigned long long)sound_observation.oki_voice_selections[0u],
            (unsigned long long)sound_observation.oki_voice_selections[1u],
            (unsigned long long)sound_observation.oki_stops[0u],
            (unsigned long long)sound_observation.oki_stops[1u],
            (unsigned long long)sound_observation.oki_rejected_selections[0u],
            (unsigned long long)sound_observation.oki_rejected_selections[1u],
            (unsigned long long)sound_observation.oki_ignored_controls[0u],
            (unsigned long long)sound_observation.oki_ignored_controls[1u],
            (unsigned long long)sound_observation.oki_voice_starts[0u],
            (unsigned long long)sound_observation.oki_voice_starts[1u],
            (unsigned long long)sound_observation.pcm_nonzero_frames,
            (unsigned long long)input_observation.dip_reads,
            (unsigned long long)input_observation.player_reads,
            (unsigned long long)input_observation.system_reads,
            (unsigned long long)input_observation.coin_reads,
            (lib_u32)coin_window_observed,
            (unsigned long long)(coin_window_observed ?
                coin_window_after.dip_reads - coin_window_before.dip_reads : 0u),
            (unsigned long long)(coin_window_observed ?
                coin_window_after.player_reads - coin_window_before.player_reads : 0u),
            (unsigned long long)(coin_window_observed ?
                coin_window_after.system_reads - coin_window_before.system_reads : 0u),
            (unsigned long long)(coin_window_observed ?
                coin_window_after.coin_reads - coin_window_before.coin_reads : 0u),
            (lib_u32)start_window_observed,
            (unsigned long long)(start_window_observed ?
                start_window_after.dip_reads - start_window_before.dip_reads : 0u),
            (unsigned long long)(start_window_observed ?
                start_window_after.player_reads - start_window_before.player_reads : 0u),
            (unsigned long long)(start_window_observed ?
                start_window_after.system_reads - start_window_before.system_reads : 0u),
            (unsigned long long)(start_window_observed ?
                start_window_after.coin_reads - start_window_before.coin_reads : 0u),
            (unsigned long long)video_observation.vblank_events,
            (unsigned long long)video_observation.crtc_byte_writes,
            (unsigned long long)video_observation.sprite_flag_byte_writes,
            (unsigned long long)video_observation.sprite_latch_events,
            (unsigned long long)video_observation.palette_commits,
            (unsigned long long)video_observation.tilemap_commits,
            (unsigned long long)sprite_protection_observation.services,
            (unsigned long long)sprite_protection_observation.accepted,
            (unsigned long long)sprite_protection_observation.rejected,
            (lib_u32)board_provider_failure.valid,
            (lib_u32)board_provider_failure.status,
            (lib_u32)board_provider_failure.access,
            (lib_u32)cop_provider_failure.valid,
            (lib_u32)cop_provider_failure.role,
            (lib_u32)cop_provider_failure.command_admission,
            (lib_u32)cop_provider_failure.status,
            (lib_u32)cop_provider_failure.access);
        for (lib_u8 index = 0u; index < frame_sample_count; ++index) {
            lib_c_printf("MYRAIDENII:STARTUP-PROBE:FRAME-SAMPLE index=%u executed=%llu "
                "digest=%016llx nonblack=%llu sound-command-0=%u sound-command-1=%u "
                "sound-interrupt-pending=%u\n", index + 1u,
                (unsigned long long)frame_samples[index].executed,
                (unsigned long long)frame_samples[index].digest,
                (unsigned long long)frame_samples[index].nonblack,
                frame_samples[index].sound_command_0, frame_samples[index].sound_command_1,
                (lib_u32)frame_samples[index].sound_interrupt_pending);
        }
        exit_code = terminal_fault ? 1 : 0;
    } else {
        lib_c_printf("MYRAIDENII:STARTUP-PROBE:FAIL status=%u\n", (lib_u32)status);
    }
    lib_release(pixels);
    if (app_raidenii_core_board_release_machine(board) != LIB_STATUS_OK ||
        app_raidenii_machine_destroy(&machine_adapter) != LIB_STATUS_OK ||
        app_raidenii_core_board_destroy(board) != LIB_STATUS_OK)
        exit_code = 1;
    app_raidenii_machine_images_destroy(images);
    return exit_code;
}
