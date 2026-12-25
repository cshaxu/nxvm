#include "kvm/base/window_frame_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/atomic_interface.h"
#include "machine/driver.h"

#include "core/snapshot_interface.h"
#include "lib/base/clock_interface.h"
#include "lib/base/sync_interface.h"

#define APP_MYNES_MACHINE_DRIVER_CPU_HZ 1789773u
#define APP_MYNES_MACHINE_DRIVER_PACING_WAIT_MAXIMUM_MS 5u
#define APP_MYNES_MACHINE_DRIVER_PACING_LAG_REBASE_MS 100u

static void app_mynes_machine_driver_clear_staged_audio(app_mynes_machine_driver *driver)
{
    driver->audio_staging_read = 0u;
    driver->audio_staging_write = 0u;
    driver->audio_staging_count = 0u;
}

/* The native stream need only be reset after this Driver has actually handed
 * it PCM.  A new stream has no guest audio to discard, and waiting for its
 * worker attachment would make first reset depend on the host endpoint. */
static void app_mynes_machine_driver_clear_submitted_audio(app_mynes_machine_driver *driver)
{
    app_mynes_machine_driver_clear_staged_audio(driver);
    if (driver->audio != LIB_NULL && driver->audio_needs_clear != LIB_FALSE &&
        lib_audio_pcm_stream_clear(driver->audio) == LIB_STATUS_OK)
        driver->audio_needs_clear = LIB_FALSE;
}

static void app_mynes_machine_driver_capture_audio(app_mynes_machine_driver *driver)
{
    lib_u16 capacity;
    lib_u16 captured;

    while (driver->audio_staging_count < APP_MYNES_MACHINE_DRIVER_AUDIO_STAGING_CAPACITY) {
        capacity = (lib_u16)(APP_MYNES_MACHINE_DRIVER_AUDIO_STAGING_CAPACITY -
            driver->audio_staging_count);
        if (capacity > APP_MYNES_MACHINE_DRIVER_AUDIO_STAGING_CAPACITY - driver->audio_staging_write)
            capacity = (lib_u16)(APP_MYNES_MACHINE_DRIVER_AUDIO_STAGING_CAPACITY -
                driver->audio_staging_write);
        if (app_mynes_core_machine_take_audio(driver->machine,
                &driver->audio_staging[driver->audio_staging_write], capacity,
                &captured) != LIB_STATUS_OK) return;
        if (captured == 0u) return;
        driver->audio_staging_write = (lib_u16)((driver->audio_staging_write + captured) %
            APP_MYNES_MACHINE_DRIVER_AUDIO_STAGING_CAPACITY);
        driver->audio_staging_count = (lib_u16)(driver->audio_staging_count + captured);
        if (captured < capacity) return;
    }
}

static void app_mynes_machine_driver_reset_pacing(app_mynes_machine_driver *driver)
{
    app_mynes_core_observation observation = { 0 };
    if (driver->turbo) return;
    driver->pacing_ready = lib_base_clock_milliseconds(&driver->pacing_origin_ms) == LIB_STATUS_OK;
    if (driver->machine == LIB_NULL ||
        app_mynes_core_machine_observe(driver->machine, &observation) != LIB_STATUS_OK)
        driver->pacing_origin_cycles = 0u;
    else driver->pacing_origin_cycles = observation.cycles;
}

static void app_mynes_machine_driver_pace(app_mynes_machine_driver *driver)
{
    app_mynes_core_observation observation;
    lib_u64 now;
    lib_u64 elapsed;
    lib_u64 due;
    if (!driver->pacing_ready) return;
    if (app_mynes_core_machine_observe(driver->machine, &observation) != LIB_STATUS_OK) return;
    elapsed = (observation.cycles - driver->pacing_origin_cycles) * 1000u /
        APP_MYNES_MACHINE_DRIVER_CPU_HZ;
    due = driver->pacing_origin_ms + elapsed;
    for (;;) {
        lib_u64 wait;
        if (lib_base_clock_milliseconds(&now) != LIB_STATUS_OK) return;
        if (now >= due) {
            if (now - due > APP_MYNES_MACHINE_DRIVER_PACING_LAG_REBASE_MS) {
                driver->pacing_origin_ms = now;
                driver->pacing_origin_cycles = observation.cycles;
            }
            return;
        }
        if (lib_atomic_i32_load_explicit(&driver->stop_requested,
                LIB_MEMORY_ORDER_SEQ_CST) != 0) return;
        wait = due - now;
        lib_base_sync_sleep_milliseconds((lib_u32)(wait > APP_MYNES_MACHINE_DRIVER_PACING_WAIT_MAXIMUM_MS ?
            APP_MYNES_MACHINE_DRIVER_PACING_WAIT_MAXIMUM_MS : wait));
    }
}

static void app_mynes_machine_driver_drain_audio(app_mynes_machine_driver *driver)
{
    lib_u32 queued;
    lib_u32 writable;
    lib_i16 pcm[LIB_AUDIO_PCM_STREAM_MAX_FRAMES_PER_SUBMISSION];
    lib_status status;
    lib_u32 accepted;
    lib_u32 index;

    if (driver->audio == LIB_NULL) return;
    app_mynes_machine_driver_capture_audio(driver);
    while (driver->audio_staging_count >= APP_MYNES_MACHINE_DRIVER_AUDIO_PLAY_BLOCK) {
        if (lib_audio_pcm_stream_query(driver->audio, &queued, &writable) != LIB_STATUS_OK ||
            writable < APP_MYNES_MACHINE_DRIVER_AUDIO_PLAY_BLOCK) return;
        for (index = 0u; index < APP_MYNES_MACHINE_DRIVER_AUDIO_PLAY_BLOCK; ++index) {
            lib_i32 mixed = driver->audio_staging[(driver->audio_staging_read + index) %
                APP_MYNES_MACHINE_DRIVER_AUDIO_STAGING_CAPACITY];
            if (mixed > 32767) pcm[index] = 32767;
            else if (mixed < -32768) pcm[index] = -32768;
            else pcm[index] = (lib_i16)mixed;
        }
        status = lib_audio_pcm_stream_enqueue(driver->audio, pcm,
            APP_MYNES_MACHINE_DRIVER_AUDIO_PLAY_BLOCK, &accepted);
        if (accepted != 0u) driver->audio_needs_clear = LIB_TRUE;
        driver->audio_staging_read = (lib_u16)((driver->audio_staging_read + accepted) %
            APP_MYNES_MACHINE_DRIVER_AUDIO_STAGING_CAPACITY);
        driver->audio_staging_count = (lib_u16)(driver->audio_staging_count - accepted);
        if (status != LIB_STATUS_OK || accepted != APP_MYNES_MACHINE_DRIVER_AUDIO_PLAY_BLOCK) return;
    }
}

#define APP_MYNES_MACHINE_DRIVER_FACTOR(count) ((count) == 0u ? 16u : (count) == 1u ? 12u : 9u)
#define APP_MYNES_MACHINE_DRIVER_RED(rgb, mask) ((((rgb) >> 16u) * APP_MYNES_MACHINE_DRIVER_FACTOR((((mask) >> 1u) & 1u) + (((mask) >> 2u) & 1u)) + 8u) / 16u)
#define APP_MYNES_MACHINE_DRIVER_GREEN(rgb, mask) (((((rgb) >> 8u) & 0xffu) * APP_MYNES_MACHINE_DRIVER_FACTOR(((mask) & 1u) + (((mask) >> 2u) & 1u)) + 8u) / 16u)
#define APP_MYNES_MACHINE_DRIVER_BLUE(rgb, mask) ((((rgb) & 0xffu) * APP_MYNES_MACHINE_DRIVER_FACTOR(((mask) & 1u) + (((mask) >> 1u) & 1u)) + 8u) / 16u)
#define APP_MYNES_MACHINE_DRIVER_EMPHASIZED(rgb, mask) ((APP_MYNES_MACHINE_DRIVER_RED((rgb), (mask)) << 16u) | (APP_MYNES_MACHINE_DRIVER_GREEN((rgb), (mask)) << 8u) | APP_MYNES_MACHINE_DRIVER_BLUE((rgb), (mask)))
#define APP_MYNES_MACHINE_DRIVER_COLOR_SET(rgb) APP_MYNES_MACHINE_DRIVER_EMPHASIZED((rgb), 0u), \
    APP_MYNES_MACHINE_DRIVER_EMPHASIZED((rgb), 1u), APP_MYNES_MACHINE_DRIVER_EMPHASIZED((rgb), 2u), \
    APP_MYNES_MACHINE_DRIVER_EMPHASIZED((rgb), 3u), APP_MYNES_MACHINE_DRIVER_EMPHASIZED((rgb), 4u), \
    APP_MYNES_MACHINE_DRIVER_EMPHASIZED((rgb), 5u), APP_MYNES_MACHINE_DRIVER_EMPHASIZED((rgb), 6u), \
    APP_MYNES_MACHINE_DRIVER_EMPHASIZED((rgb), 7u)

/* Nestopia's established NTSC base palette.  A 2C02 produces composite video,
 * not fixed RGB, so no unique palette exists; this replaces the former muted
 * project approximation with a widely used, saturated host presentation. */
static const lib_u32 app_mynes_machine_driver_rgb_table[512] = {
    APP_MYNES_MACHINE_DRIVER_COLOR_SET(0x666666u),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0x002a88u),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0x1412a7u),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0x3b00a4u),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0x5c007eu),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0x6e0040u),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0x6c0600u),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0x561d00u),
    APP_MYNES_MACHINE_DRIVER_COLOR_SET(0x333500u),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0x0b4800u),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0x005200u),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0x004f08u),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0x00404du),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0u),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0u),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0u),
    APP_MYNES_MACHINE_DRIVER_COLOR_SET(0xadadadu),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0x155fd9u),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0x4240ffu),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0x7527feu),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0xa01accu),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0xb71e7bu),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0xb53120u),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0x994e00u),
    APP_MYNES_MACHINE_DRIVER_COLOR_SET(0x6b6d00u),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0x388700u),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0x0c9300u),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0x008f32u),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0x007c8du),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0u),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0u),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0u),
    APP_MYNES_MACHINE_DRIVER_COLOR_SET(0xfffeffu),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0x64b0ffu),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0x9290ffu),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0xc676ffu),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0xf36affu),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0xfe6eccu),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0xfe8170u),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0xea9e22u),
    APP_MYNES_MACHINE_DRIVER_COLOR_SET(0xbcbe00u),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0x88d800u),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0x5ce430u),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0x45e082u),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0x48cddeu),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0x4f4f4fu),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0u),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0u),
    APP_MYNES_MACHINE_DRIVER_COLOR_SET(0xfffeffu),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0xc0dfffu),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0xd3d2ffu),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0xe8c8ffu),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0xfbc2ffu),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0xfec4eau),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0xfeccc5u),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0xf7d8a5u),
    APP_MYNES_MACHINE_DRIVER_COLOR_SET(0xe4e594u),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0xcfef96u),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0xbdf4abu),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0xb3f3ccu),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0xb5ebf2u),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0xb8b8b8u),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0u),APP_MYNES_MACHINE_DRIVER_COLOR_SET(0u)
};

static lib_u32 app_mynes_machine_driver_rgb(lib_u16 sample)
{
    return app_mynes_machine_driver_rgb_table[((sample >> 6u) & 7u) + ((sample & 0x3fu) << 3u)];
}

static const lib_u32 app_mynes_machine_driver_rgbi[16] = {
    0x000000u,0x0000aau,0x00aa00u,0x00aaaau,0xaa0000u,0xaa00aau,0xaa5500u,0xaaaaaau,
    0x555555u,0x5555ffu,0x55ff55u,0x55ffffu,0xff5555u,0xff55ffu,0xffff55u,0xffffffu
};

static lib_u8 app_mynes_machine_driver_nearest_rgbi(lib_u32 rgb)
{
    lib_u32 best = 0u;
    lib_u32 best_distance = LIB_UINT32_MAX;
    lib_u32 index;
    for (index = 0u; index < 16u; ++index) {
        lib_i32 red = (lib_i32)(rgb >> 16u) - (lib_i32)(app_mynes_machine_driver_rgbi[index] >> 16u);
        lib_i32 green = (lib_i32)((rgb >> 8u) & 0xffu) -
            (lib_i32)((app_mynes_machine_driver_rgbi[index] >> 8u) & 0xffu);
        lib_i32 blue = (lib_i32)(rgb & 0xffu) - (lib_i32)(app_mynes_machine_driver_rgbi[index] & 0xffu);
        lib_u32 distance = (lib_u32)(red * red + green * green + blue * blue);
        if (distance < best_distance) { best_distance = distance; best = index; }
    }
    return (lib_u8)best;
}
enum {
    APP_MYNES_MACHINE_DRIVER_BINDING_A_K,
    APP_MYNES_MACHINE_DRIVER_BINDING_A_ALT_LEFT,
    APP_MYNES_MACHINE_DRIVER_BINDING_A_ALT_RIGHT,
    APP_MYNES_MACHINE_DRIVER_BINDING_A_ALT_VIRTUAL,
    APP_MYNES_MACHINE_DRIVER_BINDING_B_J,
    APP_MYNES_MACHINE_DRIVER_BINDING_B_CONTROL_LEFT,
    APP_MYNES_MACHINE_DRIVER_BINDING_B_CONTROL_RIGHT,
    APP_MYNES_MACHINE_DRIVER_BINDING_B_CONTROL_VIRTUAL,
    APP_MYNES_MACHINE_DRIVER_BINDING_SELECT_SHIFT_LEFT,
    APP_MYNES_MACHINE_DRIVER_BINDING_SELECT_SHIFT_RIGHT,
    APP_MYNES_MACHINE_DRIVER_BINDING_SELECT_SHIFT_VIRTUAL,
    APP_MYNES_MACHINE_DRIVER_BINDING_START_ENTER,
    APP_MYNES_MACHINE_DRIVER_BINDING_UP_W,
    APP_MYNES_MACHINE_DRIVER_BINDING_DOWN_S,
    APP_MYNES_MACHINE_DRIVER_BINDING_LEFT_A,
    APP_MYNES_MACHINE_DRIVER_BINDING_RIGHT_D
};

static lib_u8 app_mynes_machine_driver_modifier_binding(const kvm_types_input_event *event,
    lib_u16 scan_code, lib_u8 left, lib_u8 right, lib_u8 virtual)
{
    if (event->data.key.scan_code != scan_code) return virtual;
    return (event->data.key.flags & LIB_KEY_FLAG_EXTENDED) != 0u ? right : left;
}

static lib_u8 app_mynes_machine_driver_binding_for_key(const kvm_types_input_event *event)
{
    /* KVM deliberately normalizes both physical sides of a modifier to one
     * neutral key.  A scan code distinguishes simultaneous physical sides
     * when present; virtual keyboards and RDP may omit it and use the third,
     * scan-less binding without changing the controller mapping. */
    if (event->data.key.key == 'K') return APP_MYNES_MACHINE_DRIVER_BINDING_A_K;
    if (event->data.key.key == LIB_KEY_ALT)
        return app_mynes_machine_driver_modifier_binding(event, 0x38u,
            APP_MYNES_MACHINE_DRIVER_BINDING_A_ALT_LEFT, APP_MYNES_MACHINE_DRIVER_BINDING_A_ALT_RIGHT,
            APP_MYNES_MACHINE_DRIVER_BINDING_A_ALT_VIRTUAL);
    if (event->data.key.key == 'J') return APP_MYNES_MACHINE_DRIVER_BINDING_B_J;
    if (event->data.key.key == LIB_KEY_CONTROL)
        return app_mynes_machine_driver_modifier_binding(event, 0x1du,
            APP_MYNES_MACHINE_DRIVER_BINDING_B_CONTROL_LEFT, APP_MYNES_MACHINE_DRIVER_BINDING_B_CONTROL_RIGHT,
            APP_MYNES_MACHINE_DRIVER_BINDING_B_CONTROL_VIRTUAL);
    if (event->data.key.key == LIB_KEY_SHIFT) {
        if (event->data.key.scan_code == 0x2au) return APP_MYNES_MACHINE_DRIVER_BINDING_SELECT_SHIFT_LEFT;
        if (event->data.key.scan_code == 0x36u) return APP_MYNES_MACHINE_DRIVER_BINDING_SELECT_SHIFT_RIGHT;
        return APP_MYNES_MACHINE_DRIVER_BINDING_SELECT_SHIFT_VIRTUAL;
    }
    if (event->data.key.key == LIB_KEY_ENTER) return APP_MYNES_MACHINE_DRIVER_BINDING_START_ENTER;
    if (event->data.key.key == 'W') return APP_MYNES_MACHINE_DRIVER_BINDING_UP_W;
    if (event->data.key.key == 'S') return APP_MYNES_MACHINE_DRIVER_BINDING_DOWN_S;
    if (event->data.key.key == 'A') return APP_MYNES_MACHINE_DRIVER_BINDING_LEFT_A;
    if (event->data.key.key == 'D') return APP_MYNES_MACHINE_DRIVER_BINDING_RIGHT_D;
    return 0xffu;
}

static lib_u8 app_mynes_machine_driver_button_for_text(lib_u32 scalar)
{
    if (scalar == '\r' || scalar == '\n') return 3u;
    if (scalar == 'w' || scalar == 'W') return 4u;
    if (scalar == 's' || scalar == 'S') return 5u;
    if (scalar == 'a' || scalar == 'A') return 6u;
    if (scalar == 'd' || scalar == 'D') return 7u;
    if (scalar == 'j' || scalar == 'J') return 1u;
    if (scalar == 'k' || scalar == 'K') return 0u;
    return 0xffu;
}

static lib_u8 app_mynes_machine_driver_buttons_for_bindings(lib_u16 bindings)
{
    /* Enter and the four directions occupy bits 11..15 in controller order.
     * The first three buttons each accept multiple physical bindings. */
    lib_u8 buttons = (lib_u8)((bindings & 0xf800u) >> 8u);

    if ((bindings & 0x000fu) != 0u) buttons |= 0x01u;
    if ((bindings & 0x00f0u) != 0u) buttons |= 0x02u;
    if ((bindings & 0x0700u) != 0u) buttons |= 0x04u;
    return buttons;
}

static void app_mynes_machine_driver_publish_buttons(app_mynes_machine_driver *driver)
{
    lib_u32 index;
    lib_u16 bindings = 0u;
    lib_u8 buttons;

    for (index = 0u; index < APP_MYNES_MACHINE_DRIVER_INPUT_SOURCE_CAPACITY; ++index)
        bindings |= driver->input_source_bindings[index];
    buttons = app_mynes_machine_driver_buttons_for_bindings(bindings);
    if ((buttons & 0x30u) == 0x30u) buttons &= (lib_u8)~0x30u;
    if ((buttons & 0xc0u) == 0xc0u) buttons &= (lib_u8)~0xc0u;
    (void)app_mynes_core_machine_set_buttons(driver->machine, buttons);
}

static void app_mynes_machine_driver_clear_inputs(app_mynes_machine_driver *driver)
{
    lib_u32 index;
    for (index = 0u; index < APP_MYNES_MACHINE_DRIVER_INPUT_SOURCE_CAPACITY; ++index) {
        driver->input_source_identities[index] = 0u;
        driver->input_source_bindings[index] = 0u;
        driver->input_source_active[index] = LIB_FALSE;
    }
    if (driver->machine != LIB_NULL) {
        (void)app_mynes_core_machine_clear_transient_buttons(driver->machine);
        app_mynes_machine_driver_publish_buttons(driver);
    }
}

static lib_u32 app_mynes_machine_driver_find_source(const app_mynes_machine_driver *driver, lib_u64 identity)
{
    lib_u32 index;
    for (index = 0u; index < APP_MYNES_MACHINE_DRIVER_INPUT_SOURCE_CAPACITY; ++index)
        if (driver->input_source_active[index] &&
            driver->input_source_identities[index] == identity) return index;
    return APP_MYNES_MACHINE_DRIVER_INPUT_SOURCE_CAPACITY;
}

static lib_u32 app_mynes_machine_driver_admit_source(app_mynes_machine_driver *driver, lib_u64 identity)
{
    lib_u32 index = app_mynes_machine_driver_find_source(driver, identity);
    if (index != APP_MYNES_MACHINE_DRIVER_INPUT_SOURCE_CAPACITY) return index;
    for (index = 0u; index < APP_MYNES_MACHINE_DRIVER_INPUT_SOURCE_CAPACITY; ++index)
        if (!driver->input_source_active[index]) {
            driver->input_source_identities[index] = identity;
            driver->input_source_active[index] = LIB_TRUE;
            return index;
        }
    return APP_MYNES_MACHINE_DRIVER_INPUT_SOURCE_CAPACITY;
}

lib_status app_mynes_machine_driver_create(app_mynes_machine_driver **out_driver,
    const app_mynes_machine_driver_options *options)
{
    app_mynes_machine_driver *driver;

    if (out_driver == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_driver = LIB_NULL;
    if (options == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    driver = lib_allocate_zero(1u, sizeof(*driver));
    if (driver == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    driver->initial_ram_byte = options->initial_ram_byte;
    driver->text_output = options->text_output;
    if (options->audio_enabled != LIB_FALSE) {
        lib_status audio_status = lib_audio_pcm_stream_create(&(lib_audio_pcm_stream_options) {
            .sample_rate = 48000u, .channel_count = 1u
        }, &driver->audio);
        /* Input, video and CPU execution remain useful in an RDP session or
         * host without a playback endpoint.  Audio is an optional host sink;
         * preserve the machine rather than reject its construction. */
        if (audio_status != LIB_STATUS_OK && audio_status != LIB_STATUS_IO_ERROR &&
            audio_status != LIB_STATUS_UNSUPPORTED) {
            lib_release(driver);
            return audio_status;
        }
    }
    lib_atomic_i32_initialize(&driver->stop_requested, 0);
    lib_atomic_i32_initialize(&driver->debug_stop_requested, 0);
    lib_atomic_i32_initialize(&driver->input_reset_requested, 0);
    *out_driver = driver;
    return LIB_STATUS_OK;
}

lib_status app_mynes_machine_driver_destroy(app_mynes_machine_driver *driver)
{
    if (driver == LIB_NULL) return LIB_STATUS_OK;
    if (lib_audio_pcm_stream_destroy(&driver->audio) != LIB_STATUS_OK) return LIB_STATUS_IO_ERROR;
    app_mynes_core_machine_destroy(driver->machine);
    lib_release(driver);
    return LIB_STATUS_OK;
}

lib_status app_mynes_machine_driver_make_driver(app_mynes_machine_driver *driver,
    emulator_machine_driver *out_emulator_driver)
{
    if (driver == LIB_NULL || out_emulator_driver == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_emulator_driver = (emulator_machine_driver) {
        .context = driver,
        .reset = app_mynes_machine_driver_reset,
        .run = app_mynes_machine_driver_run,
        .request_stop = app_mynes_machine_driver_request_stop,
        .request_wake = app_mynes_machine_driver_request_wake,
        .set_heartbeat = app_mynes_machine_driver_set_heartbeat,
        .set_executor_callback = app_mynes_machine_driver_set_executor_callback,
        .deliver_input = app_mynes_machine_driver_deliver_input,
        .copy_frame = app_mynes_machine_driver_copy_frame,
        .set_removable_media = app_mynes_machine_driver_set_media,
        .begin_state_read = app_mynes_machine_driver_begin_state_read,
        .take_state_read_result = app_mynes_machine_driver_take_state_read_result,
        .write_state = app_mynes_machine_driver_write_state,
        .execute_debug = app_mynes_machine_driver_execute_debug,
        .take_debug_stop = app_mynes_machine_driver_take_debug_stop,
        .cancel_debug = app_mynes_machine_driver_cancel_debug
    };
    return LIB_STATUS_OK;
}

lib_status app_mynes_machine_driver_begin_state_read(void *context,
    const emulator_machine_state_writer *writer)
{
    app_mynes_machine_driver *driver = context;
    if (driver == LIB_NULL || driver->machine == LIB_NULL || writer == LIB_NULL ||
        writer->write == LIB_NULL || driver->state_read_ready) return LIB_STATUS_INVALID_STATE;
    driver->state_read_status = app_mynes_core_snapshot_write(driver->machine,
        writer->write, writer->context);
    driver->state_read_ready = LIB_TRUE;
    return LIB_STATUS_OK;
}

lib_bool app_mynes_machine_driver_take_state_read_result(void *context, lib_status *out_status)
{
    app_mynes_machine_driver *driver = context;
    if (driver == LIB_NULL || out_status == LIB_NULL || !driver->state_read_ready)
        return LIB_FALSE;
    *out_status = driver->state_read_status;
    driver->state_read_ready = LIB_FALSE;
    return LIB_TRUE;
}

lib_status app_mynes_machine_driver_write_state(void *context,
    const emulator_machine_state_reader *reader)
{
    app_mynes_machine_driver *driver = context;
    lib_status status;
    if (driver == LIB_NULL || driver->machine == LIB_NULL || reader == LIB_NULL ||
        reader->read == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    status = app_mynes_core_snapshot_read(driver->machine, reader->read, reader->context);
    if (status == LIB_STATUS_OK) {
        /* Restore starts a new run without reset: retire the previous run's
         * stop latch and frame cache only after the image has committed. */
        lib_atomic_i32_store_explicit(&driver->stop_requested, 0, LIB_MEMORY_ORDER_SEQ_CST);
        driver->published_frame_revision = 0u;
        app_mynes_machine_driver_clear_submitted_audio(driver);
        app_mynes_machine_driver_reset_pacing(driver);
    }
    return status;
}

void app_mynes_machine_driver_request_input_reset(app_mynes_machine_driver *driver)
{
    if (driver == LIB_NULL) return;
    lib_atomic_i32_store_explicit(&driver->input_reset_requested, 1,
        LIB_MEMORY_ORDER_SEQ_CST);
}

lib_bool app_mynes_machine_driver_has_cartridge(const app_mynes_machine_driver *driver)
{
    return driver != LIB_NULL && driver->machine != LIB_NULL;
}

lib_bool app_mynes_machine_driver_reset(void *context)
{
    app_mynes_machine_driver *driver = context;

    if (driver == LIB_NULL || driver->machine == LIB_NULL) return LIB_FALSE;
    lib_atomic_i32_store_explicit(&driver->stop_requested, 0, LIB_MEMORY_ORDER_SEQ_CST);
    lib_atomic_i32_store_explicit(&driver->debug_stop_requested, 0, LIB_MEMORY_ORDER_SEQ_CST);
    app_mynes_machine_driver_clear_submitted_audio(driver);
    app_mynes_machine_driver_reset_pacing(driver);
    return app_mynes_core_machine_reset(driver->machine, APP_MYNES_CORE_RESET_POWER) == LIB_STATUS_OK;
}

lib_bool app_mynes_machine_driver_get_turbo(const void *context)
{
    const app_mynes_machine_driver *driver = context;
    return driver->turbo;
}

void app_mynes_machine_driver_set_turbo(void *context, lib_bool enabled)
{
    app_mynes_machine_driver *driver = context;
    driver->turbo = enabled;
    driver->pacing_ready = LIB_FALSE;
}

lib_bool app_mynes_machine_driver_run(void *context)
{
    app_mynes_machine_driver *driver = context;
    app_mynes_core_run_result result;

    if (driver == LIB_NULL) return LIB_FALSE;
    if (lib_atomic_i32_exchange_explicit(&driver->input_reset_requested, 0,
            LIB_MEMORY_ORDER_SEQ_CST) != 0) {
        app_mynes_machine_driver_clear_inputs(driver);
    }
    if (driver->executor_callback != LIB_NULL)
        driver->executor_callback(driver->executor_context);
    if (lib_atomic_i32_load_explicit(&driver->stop_requested,
            LIB_MEMORY_ORDER_SEQ_CST) != 0) return LIB_TRUE;
    if (driver->machine == LIB_NULL) return LIB_FALSE;
    if (app_mynes_core_machine_run(driver->machine, 256u, 1024u, &result) != LIB_STATUS_OK)
        return LIB_FALSE;
    if (!driver->turbo) {
        app_mynes_machine_driver_drain_audio(driver);
        app_mynes_machine_driver_pace(driver);
    } else if (driver->audio != LIB_NULL) {
        /* Consume APU output without queuing accelerated sound for later playback. */
        app_mynes_machine_driver_capture_audio(driver);
        app_mynes_machine_driver_clear_staged_audio(driver);
    }
    if (result.trap_valid || result.reason == APP_MYNES_CORE_MACHINE_STOP_BREAKPOINT)
        lib_atomic_i32_store_explicit(&driver->debug_stop_requested,
        1, LIB_MEMORY_ORDER_SEQ_CST);
    if (driver->executor_callback != LIB_NULL)
        driver->executor_callback(driver->executor_context);
    return LIB_TRUE;
}

void app_mynes_machine_driver_request_stop(void *context)
{
    app_mynes_machine_driver *driver = context;
    if (driver != LIB_NULL) lib_atomic_i32_store_explicit(&driver->stop_requested,
        1, LIB_MEMORY_ORDER_SEQ_CST);
}

void app_mynes_machine_driver_request_wake(void *context)
{
    /* The executor services callbacks at both ends of every slice. Its only
     * pacing wait is bounded to five milliseconds and has no wake handle. */
    (void)context;
}

void app_mynes_machine_driver_set_heartbeat(void *context, lib_bool enabled)
{
    app_mynes_machine_driver *driver = context;
    if (driver == LIB_NULL) return;
    if (driver->turbo) enabled = LIB_FALSE;
    if (driver->audio != LIB_NULL && (enabled != LIB_FALSE ||
        driver->audio_needs_clear != LIB_FALSE)) {
        if (lib_audio_pcm_stream_set_active(driver->audio, enabled) == LIB_STATUS_OK &&
            enabled == LIB_FALSE)
            driver->audio_needs_clear = LIB_FALSE;
    }
    if (!enabled) app_mynes_machine_driver_clear_staged_audio(driver);
    if (enabled) app_mynes_machine_driver_reset_pacing(driver);
}

void app_mynes_machine_driver_set_executor_callback(void *context,
    emulator_machine_executor_callback callback, void *callback_context)
{
    app_mynes_machine_driver *driver = context;
    if (driver == LIB_NULL) return;
    driver->executor_callback = callback;
    driver->executor_context = callback_context;
}

void app_mynes_machine_driver_deliver_input(void *context, const kvm_types_input_event *event)
{
    app_mynes_machine_driver *driver = context;
    lib_u8 binding;
    lib_u16 mask;
    lib_u32 source;

    if (driver == LIB_NULL || event == LIB_NULL || driver->machine == LIB_NULL) return;
    if (event->type == KVM_TYPES_EVENT_SOURCE_RETIRED) {
        source = app_mynes_machine_driver_find_source(driver, event->origin.identity);
        if (source == APP_MYNES_MACHINE_DRIVER_INPUT_SOURCE_CAPACITY) return;
        driver->input_source_identities[source] = 0u;
        driver->input_source_bindings[source] = 0u;
        driver->input_source_active[source] = LIB_FALSE;
        app_mynes_machine_driver_publish_buttons(driver);
        return;
    }
    if (event->type != KVM_TYPES_EVENT_KEY || lib_atomic_i32_load_explicit(
            &driver->input_reset_requested, LIB_MEMORY_ORDER_SEQ_CST) != 0) return;
    if (!event->data.key.key) {
        if (!event->data.key.pressed) return;
        const lib_u8 button = app_mynes_machine_driver_button_for_text(event->data.key.scalar);
        if (button != 0xffu)
            (void)app_mynes_core_machine_tap_buttons(driver->machine, (lib_u8)(1u << button));
        return;
    }
    binding = app_mynes_machine_driver_binding_for_key(event);
    if (binding == 0xffu) return;
    source = app_mynes_machine_driver_admit_source(driver, event->origin.identity);
    if (source == APP_MYNES_MACHINE_DRIVER_INPUT_SOURCE_CAPACITY) return;
    mask = (lib_u16)(1u << binding);
    if (event->data.key.pressed) {
        /* A NES only observes input on its next controller latch.  Preserve
         * every mapped make until that latch even if an RDP/virtual keyboard
         * delivers its paired break before the guest samples it.  The source
         * binding still owns held input and release semantics. */
        (void)app_mynes_core_machine_tap_buttons(driver->machine,
            app_mynes_machine_driver_buttons_for_bindings(mask));
        driver->input_source_bindings[source] |= mask;
    } else driver->input_source_bindings[source] &= (lib_u16)~mask;
    app_mynes_machine_driver_publish_buttons(driver);
}

lib_status app_mynes_machine_driver_copy_frame(void *context, kvm_types_window_frame_storage *out_frame,
    lib_bool *produced)
{
    app_mynes_machine_driver *driver = context;
    app_mynes_core_machine_video video;
    lib_status status;
    lib_u32 index;

    if (driver == LIB_NULL || out_frame == LIB_NULL || produced == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *produced = LIB_FALSE;
    if (driver->machine == LIB_NULL) return LIB_STATUS_OK;
    status = app_mynes_core_machine_copy_video(driver->machine, driver->video_samples,
        APP_MYNES_CORE_MACHINE_VIDEO_SAMPLE_CAPACITY, &video);
    if (status != LIB_STATUS_OK) return status;
    if (!video.ready || video.revision == driver->published_frame_revision)
        return LIB_STATUS_OK;
    if (driver->text_output) {
        lib_u32 row;
        lib_u32 column;
        status = kvm_base_window_frame_prepare_text(out_frame, 80u, 25u, 80u, LIB_FALSE);
        if (status != LIB_STATUS_OK) return status;
        out_frame->data.text->cursor_mode = KVM_TYPES_CURSOR_DISABLED;
        out_frame->data.text->font_height = 16u;
        lib_memory_copy(out_frame->data.text->text_palette, app_mynes_machine_driver_rgbi,
            sizeof(app_mynes_machine_driver_rgbi));
        for (row = 0u; row < 25u; ++row) for (column = 0u; column < 80u; ++column) {
            static const lib_u8 glyphs[] = {' ', '.', ':', '-', '=', '+', '*', '#', '%', '@', 0u};
            lib_u32 source_y_begin = row * 240u / 25u;
            lib_u32 source_y_end = (row + 1u) * 240u / 25u;
            lib_u32 source_x_begin;
            lib_u32 source_x_end;
            lib_u32 total_red = 0u;
            lib_u32 total_green = 0u;
            lib_u32 total_blue = 0u;
            lib_u32 samples = 0u;
            lib_u32 source_y;
            lib_u32 source_x;
            kvm_types_text_cell *cell = &out_frame->data.text->cells[row * 80u + column];
            if (column < 7u || column >= 73u) {
                *cell = kvm_base_text_character(' ', 0u, KVM_TYPES_TEXT_NARROW);
                continue;
            }
            source_x_begin = (column - 7u) * 256u / 66u;
            source_x_end = (column - 6u) * 256u / 66u;
            for (source_y = source_y_begin; source_y < source_y_end; ++source_y)
                for (source_x = source_x_begin; source_x < source_x_end; ++source_x) {
                    lib_u32 rgb = app_mynes_machine_driver_rgb(driver->video_samples[
                        source_y * 256u + source_x]);
                    total_red += rgb >> 16u;
                    total_green += (rgb >> 8u) & 0xffu;
                    total_blue += rgb & 0xffu;
                    ++samples;
                }
            {
                lib_u32 red = total_red / samples;
                lib_u32 green = total_green / samples;
                lib_u32 blue = total_blue / samples;
                lib_u32 luminance = (77u * red + 150u * green + 29u * blue + 128u) >> 8u;
                *cell = kvm_base_text_character(glyphs[luminance * 9u / 255u],
                    app_mynes_machine_driver_nearest_rgbi((red << 16u) | (green << 8u) | blue), KVM_TYPES_TEXT_NARROW);
            }
        }
        *produced = LIB_TRUE;
        driver->published_frame_revision = video.revision;
        return LIB_STATUS_OK;
    }
    status = kvm_base_window_frame_prepare_graphics(out_frame, APP_MYNES_CORE_MACHINE_VIDEO_WIDTH,
        APP_MYNES_CORE_MACHINE_VIDEO_HEIGHT, APP_MYNES_CORE_MACHINE_VIDEO_WIDTH);
    if (status != LIB_STATUS_OK) return status;
    kvm_types_window_graphics_frame *image = out_frame->data.graphics;
    for (index = 0u; index < APP_MYNES_CORE_MACHINE_VIDEO_SAMPLE_CAPACITY; ++index)
        image->pixels[index] = app_mynes_machine_driver_rgb(driver->video_samples[index]);
    *produced = LIB_TRUE;
    driver->published_frame_revision = video.revision;
    return LIB_STATUS_OK;
}

lib_bool app_mynes_machine_driver_take_debug_stop(void *context)
{
    app_mynes_machine_driver *driver = context;
    return driver != LIB_NULL && lib_atomic_i32_exchange_explicit(
        &driver->debug_stop_requested, 0, LIB_MEMORY_ORDER_SEQ_CST) != 0;
}

void app_mynes_machine_driver_cancel_debug(void *context)
{
    app_mynes_machine_driver *driver = context;
    if (driver != LIB_NULL) lib_atomic_i32_store_explicit(&driver->debug_stop_requested,
        0, LIB_MEMORY_ORDER_SEQ_CST);
}
