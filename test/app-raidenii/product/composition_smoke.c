#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/test_interface.h"

#include "emulator/product/composition_interface.h"
#include "emulator/product/monitor_interface.h"
#include "lib/audio/pcm/stream_interface.h"
#include "lib/types/file_interface.h"
#include "app-raidenii/core/audio_interface.h"
#include "app-raidenii/machine/configuration_interface.h"
#include "app-raidenii/machine/driver_interface.h"
#include "app-raidenii/product/composition_interface.h"

static lib_status app_raidenii_test_product_image_status = LIB_STATUS_OK;
static lib_status app_raidenii_test_product_board_status = LIB_STATUS_OK;
static lib_status app_raidenii_test_product_stream_status = LIB_STATUS_OK;
static lib_status app_raidenii_test_product_machine_status = LIB_STATUS_OK;
static lib_status app_raidenii_test_product_driver_status = LIB_STATUS_OK;
static lib_i32 app_raidenii_test_product_image_load_count;
static lib_i32 app_raidenii_test_product_image_destroy_count;
static lib_i32 app_raidenii_test_product_board_destroy_count;
static lib_i32 app_raidenii_test_product_stream_destroy_count;
static lib_i32 app_raidenii_test_product_machine_destroy_count;
static lib_i32 app_raidenii_test_product_bind_count;
static lib_bool app_raidenii_test_product_release_inputs_ok = LIB_TRUE;
static lib_u32 app_raidenii_test_product_release_inputs_count;
static lib_bool app_raidenii_test_product_leave_bound;
static lib_bool app_raidenii_test_product_destroy_fails;
static lib_bool app_raidenii_test_product_release_fails;
static lib_bool app_raidenii_test_product_executor_live;
static lib_i32 app_raidenii_test_product_executor_releases;
static emulator_product_machine app_raidenii_test_product_retained_machine;

lib_bool app_raidenii_machine_release_inputs(emulator_machine *machine)
{
    lib_test_assert(machine == (emulator_machine *)(lib_uptr)5u);
    ++app_raidenii_test_product_release_inputs_count;
    return app_raidenii_test_product_release_inputs_ok;
}

lib_status app_raidenii_machine_images_load(const char *anchor,
    const char *const paths[APP_RAIDENII_MACHINE_IMAGE_COUNT],
    app_raidenii_machine_images **out_images)
{
    lib_test_assert(out_images != LIB_NULL && anchor != LIB_NULL && paths != LIB_NULL);
    ++app_raidenii_test_product_image_load_count;
    lib_test_assert(lib_text_compare(anchor, "C:\\raiden\\") == 0);
    for (lib_size index = 0u; index < APP_RAIDENII_MACHINE_IMAGE_COUNT; ++index)
        lib_test_assert(paths[index] != LIB_NULL && paths[index][0] != '\0');
    *out_images = app_raidenii_test_product_image_status == LIB_STATUS_OK ?
        (app_raidenii_machine_images *)(lib_uptr)1u : LIB_NULL;
    return app_raidenii_test_product_image_status;
}

void app_raidenii_machine_images_destroy(app_raidenii_machine_images *images)
{
    if (images != LIB_NULL) ++app_raidenii_test_product_image_destroy_count;
}

lib_status app_raidenii_machine_images_board_config(const app_raidenii_machine_images *images,
    app_raidenii_core_board_config *out_config)
{
    lib_test_assert(images != LIB_NULL && out_config != LIB_NULL);
    *out_config = (app_raidenii_core_board_config){0};
    return LIB_STATUS_OK;
}

lib_status app_raidenii_core_board_create(const app_raidenii_core_board_config *config,
    app_raidenii_core_board **out_board)
{
    lib_test_assert(config != LIB_NULL && out_board != LIB_NULL);
    *out_board = app_raidenii_test_product_board_status == LIB_STATUS_OK ?
        (app_raidenii_core_board *)(lib_uptr)2u : LIB_NULL;
    app_raidenii_test_product_executor_live = *out_board != LIB_NULL;
    return app_raidenii_test_product_board_status;
}

lib_status app_raidenii_core_board_release_machine(app_raidenii_core_board *board)
{
    if (board != LIB_NULL && app_raidenii_test_product_executor_live) {
        if (app_raidenii_test_product_release_fails) return LIB_STATUS_IO_ERROR;
        app_raidenii_test_product_executor_live = LIB_FALSE;
        ++app_raidenii_test_product_executor_releases;
    }
    return LIB_STATUS_OK;
}

lib_status app_raidenii_core_board_destroy(app_raidenii_core_board *board)
{
    lib_test_assert(!app_raidenii_test_product_executor_live);
    if (board != LIB_NULL) ++app_raidenii_test_product_board_destroy_count;
    return LIB_STATUS_OK;
}

lib_status lib_audio_pcm_stream_create(const lib_audio_pcm_stream_options *options,
    lib_audio_pcm_stream **out_stream)
{
    lib_test_assert(options != LIB_NULL && out_stream != LIB_NULL);
    lib_test_assert(options->sample_rate == APP_RAIDENII_CORE_AUDIO_PCM_SAMPLE_RATE);
    lib_test_assert(options->channel_count == APP_RAIDENII_CORE_AUDIO_PCM_CHANNELS);
    *out_stream = app_raidenii_test_product_stream_status == LIB_STATUS_OK ?
        (lib_audio_pcm_stream *)(lib_uptr)3u : LIB_NULL;
    return app_raidenii_test_product_stream_status;
}

lib_status lib_audio_pcm_stream_destroy(lib_audio_pcm_stream **stream)
{
    lib_test_assert(stream != LIB_NULL);
    if (*stream != LIB_NULL) {
        ++app_raidenii_test_product_stream_destroy_count;
        *stream = LIB_NULL;
    }
    return LIB_STATUS_OK;
}

lib_status app_raidenii_machine_create(app_raidenii_core_board *board, lib_audio_pcm_stream *stream,
    app_raidenii_machine_context **out_machine)
{
    (void)stream;
    lib_test_assert(board != LIB_NULL && out_machine != LIB_NULL);
    *out_machine = app_raidenii_test_product_machine_status == LIB_STATUS_OK ?
        (app_raidenii_machine_context *)(lib_uptr)4u : LIB_NULL;
    return app_raidenii_test_product_machine_status;
}

lib_status app_raidenii_machine_destroy(app_raidenii_machine_context **machine)
{
    lib_test_assert(machine != LIB_NULL);
    lib_test_assert(!app_raidenii_test_product_executor_live);
    if (app_raidenii_test_product_destroy_fails) return LIB_STATUS_IO_ERROR;
    if (*machine != LIB_NULL) {
        ++app_raidenii_test_product_machine_destroy_count;
        *machine = LIB_NULL;
    }
    return LIB_STATUS_OK;
}

lib_status app_raidenii_machine_driver_get(app_raidenii_machine_context *machine,
    emulator_machine_driver *out_driver)
{
    lib_test_assert(machine != LIB_NULL && out_driver != LIB_NULL);
    if (app_raidenii_test_product_driver_status != LIB_STATUS_OK) return app_raidenii_test_product_driver_status;
    *out_driver = (emulator_machine_driver){.context = machine};
    return LIB_STATUS_OK;
}

void emulator_product_monitor_provider_reject_line(void *context,
    emulator_session_command_result *out_result)
{
    (void)context;
    if (out_result != LIB_NULL) *out_result = (emulator_session_command_result){0};
}

void emulator_product_monitor_provider_submit_line(void *context,
    emulator_session_machine_state state, const char *line,
    emulator_session_command_result *out_result)
{
    (void)context;
    (void)state;
    (void)line;
    if (out_result != LIB_NULL) *out_result = (emulator_session_command_result){0};
}

void emulator_product_monitor_provider_note_runtime(void *context,
    emulator_session_machine_state prior, emulator_session_machine_state completed,
    emulator_session_command_result *out_result)
{
    (void)context;
    (void)prior;
    (void)completed;
    if (out_result != LIB_NULL) *out_result = (emulator_session_command_result){0};
}

static lib_i32 app_raidenii_test_product_run(const struct exe_nxvm_host *host,
    const nxvm_backend_definition *definition)
{
    (void)host;
    emulator_session_command_provider control = {0};
    kvm_base_hotkey_registry registry = {0};
    lib_test_assert(definition->prefer_monitor && !definition->whp && !definition->auto_start);
    lib_test_assert(definition->pause_key == LIB_KEY_ESCAPE);
    lib_test_assert(definition->machine->machine != LIB_NULL && definition->machine->bind != LIB_NULL &&
        definition->machine->destroy != LIB_NULL);
    lib_test_assert(definition->machine->bind(definition->machine->machine,
        (emulator_machine *)(lib_uptr)5u) == LIB_STATUS_OK);
    ++app_raidenii_test_product_bind_count;
    if (app_raidenii_test_product_leave_bound) {
        app_raidenii_test_product_retained_machine = *definition->machine;
        return 1;
    }
    if (definition->configure(definition->context,
            (emulator_machine *)(lib_uptr)5u, &control, &registry) != LIB_STATUS_OK) {
        lib_test_assert(definition->machine->bind(definition->machine->machine, LIB_NULL) == LIB_STATUS_OK);
        ++app_raidenii_test_product_bind_count;
        lib_test_assert(definition->machine->destroy(definition->machine->machine) == LIB_STATUS_OK);
        return 1;
    }
    lib_test_assert(control.submit_line == emulator_product_monitor_provider_submit_line &&
        !control.handle_hotkey && !control.open);
    lib_test_assert(control.handle_window_close(control.context) ==
        EMULATOR_SESSION_REQUEST_PAUSE);
    const emulator_product_monitor_provider *monitor = control.context;
    const emulator_product_help_map hotkeys = monitor->hotkeys;
    lib_test_assert(hotkeys.count == 8u && hotkeys.rows != LIB_NULL);
    lib_test_assert(lib_text_compare(hotkeys.rows[2].key, "W / A / S / D") == 0);
    lib_test_assert(lib_text_compare(hotkeys.rows[3].key, "J / K") == 0);
    {
        emulator_session_command_result result = {0};
        app_raidenii_test_product_release_inputs_count = 0u;
        control.note_runtime(control.context, EMULATOR_SESSION_MACHINE_STOPPED,
            EMULATOR_SESSION_MACHINE_RUNNING, &result);
        lib_test_assert(app_raidenii_test_product_release_inputs_count == 0u);
        control.note_runtime(control.context, EMULATOR_SESSION_MACHINE_PAUSED,
            EMULATOR_SESSION_MACHINE_RUNNING, &result);
        lib_test_assert(app_raidenii_test_product_release_inputs_count == 1u && result.request == EMULATOR_SESSION_REQUEST_NONE);
        app_raidenii_test_product_release_inputs_ok = LIB_FALSE;
        control.note_runtime(control.context, EMULATOR_SESSION_MACHINE_PAUSED,
            EMULATOR_SESSION_MACHINE_RUNNING, &result);
        lib_test_assert(app_raidenii_test_product_release_inputs_count == 2u && result.request == EMULATOR_SESSION_REQUEST_STOP &&
            lib_text_compare(result.text, "Input reset failed; stopping machine.\r\n") == 0);
        app_raidenii_test_product_release_inputs_ok = LIB_TRUE;
    }
    lib_test_assert(definition->machine->bind(definition->machine->machine, LIB_NULL) == LIB_STATUS_OK);
    ++app_raidenii_test_product_bind_count;
    if (app_raidenii_test_product_destroy_fails || app_raidenii_test_product_release_fails) {
        app_raidenii_test_product_retained_machine = *definition->machine;
        lib_test_assert(app_raidenii_test_product_retained_machine.destroy(app_raidenii_test_product_retained_machine.machine) == LIB_STATUS_IO_ERROR);
        return 1;
    }
    lib_test_assert(definition->machine->destroy(definition->machine->machine) == LIB_STATUS_OK);
    return 0;
}

static app_raidenii_product_config app_raidenii_test_product_composition_config(void)
{
    app_raidenii_product_config config = {0};

    config.directory = "C:\\raiden\\";
    for (lib_size index = 0u; index < APP_RAIDENII_MACHINE_IMAGE_COUNT; ++index)
        config.image_paths[index] = "image.bin";
    return config;
}

int main(void)
{
    const nxvm_backend_product product = {.run = app_raidenii_test_product_run};
    app_raidenii_product_config config = app_raidenii_test_product_composition_config();

    lib_test_assert(app_raidenii_product_run(&config, &product) == 0);
    lib_test_assert(app_raidenii_test_product_image_destroy_count == 1 && app_raidenii_test_product_machine_destroy_count == 1 &&
        app_raidenii_test_product_board_destroy_count == 1 && app_raidenii_test_product_bind_count == 2);
    app_raidenii_test_product_image_status = LIB_STATUS_IO_ERROR;
    lib_test_assert(app_raidenii_product_run(&config, &product) == 1);
    lib_test_assert(app_raidenii_test_product_image_destroy_count == 1 && app_raidenii_test_product_machine_destroy_count == 1 && app_raidenii_test_product_board_destroy_count == 1);
    app_raidenii_test_product_image_status = LIB_STATUS_OK;
    app_raidenii_test_product_machine_status = LIB_STATUS_NO_MEMORY;
    lib_test_assert(app_raidenii_product_run(&config, &product) == 1);
    lib_test_assert(app_raidenii_test_product_image_destroy_count == 2 && app_raidenii_test_product_stream_destroy_count == 1 && app_raidenii_test_product_board_destroy_count == 2);
    app_raidenii_test_product_machine_status = LIB_STATUS_OK;
    app_raidenii_test_product_stream_status = LIB_STATUS_IO_ERROR;
    lib_test_assert(app_raidenii_product_run(&config, &product) == 0);
    lib_test_assert(app_raidenii_test_product_image_destroy_count == 3 && app_raidenii_test_product_machine_destroy_count == 2 && app_raidenii_test_product_board_destroy_count == 3);
    app_raidenii_test_product_stream_status = LIB_STATUS_UNSUPPORTED;
    lib_test_assert(app_raidenii_product_run(&config, &product) == 0);
    lib_test_assert(app_raidenii_test_product_image_destroy_count == 4 && app_raidenii_test_product_machine_destroy_count == 3 && app_raidenii_test_product_board_destroy_count == 4);
    app_raidenii_test_product_stream_status = LIB_STATUS_NO_MEMORY;
    lib_test_assert(app_raidenii_product_run(&config, &product) == 1);
    lib_test_assert(app_raidenii_test_product_image_destroy_count == 5 && app_raidenii_test_product_machine_destroy_count == 3 && app_raidenii_test_product_board_destroy_count == 5);
    app_raidenii_test_product_stream_status = LIB_STATUS_OK;
    app_raidenii_test_product_driver_status = LIB_STATUS_INTERNAL_ERROR;
    lib_test_assert(app_raidenii_product_run(&config, &product) == 1);
    lib_test_assert(app_raidenii_test_product_image_destroy_count == 6 && app_raidenii_test_product_machine_destroy_count == 4 && app_raidenii_test_product_board_destroy_count == 6);
    app_raidenii_test_product_driver_status = LIB_STATUS_OK;
    app_raidenii_test_product_leave_bound = LIB_TRUE;
    lib_test_assert(app_raidenii_product_run(&config, &product) == 1);
    lib_test_assert(app_raidenii_test_product_image_destroy_count == 7 && app_raidenii_test_product_machine_destroy_count == 4 && app_raidenii_test_product_board_destroy_count == 6);
    lib_test_assert(app_raidenii_test_product_retained_machine.bind(app_raidenii_test_product_retained_machine.machine, LIB_NULL) == LIB_STATUS_OK);
    lib_test_assert(app_raidenii_test_product_retained_machine.destroy(app_raidenii_test_product_retained_machine.machine) == LIB_STATUS_OK);
    lib_release(app_raidenii_test_product_retained_machine.machine);
    app_raidenii_test_product_leave_bound = LIB_FALSE;
    app_raidenii_test_product_destroy_fails = LIB_TRUE;
    lib_test_assert(app_raidenii_product_run(&config, &product) == 1);
    lib_test_assert(app_raidenii_test_product_image_destroy_count == 8 && app_raidenii_test_product_machine_destroy_count == 5 && app_raidenii_test_product_board_destroy_count == 7);
    app_raidenii_test_product_destroy_fails = LIB_FALSE;
    lib_test_assert(app_raidenii_test_product_retained_machine.destroy(app_raidenii_test_product_retained_machine.machine) == LIB_STATUS_OK);
    lib_release(app_raidenii_test_product_retained_machine.machine);
    lib_test_assert(app_raidenii_test_product_image_load_count == 9 && app_raidenii_test_product_image_destroy_count == 8 &&
        app_raidenii_test_product_machine_destroy_count == 6 && app_raidenii_test_product_board_destroy_count == 8);
    lib_test_assert(app_raidenii_test_product_executor_releases == 8);
    app_raidenii_test_product_release_fails = LIB_TRUE;
    lib_test_assert(app_raidenii_product_run(&config, &product) == 1);
    lib_test_assert(app_raidenii_test_product_executor_live && app_raidenii_test_product_machine_destroy_count == 6 && app_raidenii_test_product_board_destroy_count == 8);
    app_raidenii_test_product_release_fails = LIB_FALSE;
    lib_test_assert(app_raidenii_test_product_retained_machine.destroy(app_raidenii_test_product_retained_machine.machine) == LIB_STATUS_OK);
    lib_test_assert(app_raidenii_test_product_executor_releases == 9 && app_raidenii_test_product_machine_destroy_count == 7 && app_raidenii_test_product_board_destroy_count == 9);
    lib_release(app_raidenii_test_product_retained_machine.machine);
    lib_test_assert(app_raidenii_product_run(&config, &product) == 0);
    lib_test_assert(app_raidenii_test_product_executor_releases == 10 && app_raidenii_test_product_machine_destroy_count == 8 && app_raidenii_test_product_board_destroy_count == 10);
    return 0;
}
