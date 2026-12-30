#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/test_interface.h"

#include "emulator/product/composition_interface.h"
#include "emulator/product/monitor_interface.h"
#include "lib/audio/pcm/stream_interface.h"
#include "lib/types/file_interface.h"
#include "app-myraidenii/core/audio_interface.h"
#include "app-myraidenii/machine/configuration_interface.h"
#include "app-myraidenii/machine/driver_interface.h"
#include "app-myraidenii/product/composition_interface.h"
#include "app-myraidenii/product/version_interface.h"

static lib_status app_myraidenii_test_product_image_status = LIB_STATUS_OK;
static lib_status app_myraidenii_test_product_board_status = LIB_STATUS_OK;
static lib_status app_myraidenii_test_product_stream_status = LIB_STATUS_OK;
static lib_status app_myraidenii_test_product_machine_status = LIB_STATUS_OK;
static lib_status app_myraidenii_test_product_driver_status = LIB_STATUS_OK;
static lib_i32 app_myraidenii_test_product_image_load_count;
static lib_i32 app_myraidenii_test_product_image_destroy_count;
static lib_i32 app_myraidenii_test_product_board_destroy_count;
static lib_i32 app_myraidenii_test_product_stream_destroy_count;
static lib_i32 app_myraidenii_test_product_machine_destroy_count;
static lib_i32 app_myraidenii_test_product_bind_count;
static lib_i32 app_myraidenii_test_product_hotkey_count;
static const emulator_product_monitor_provider *app_myraidenii_test_product_expected_hotkey_provider;
static lib_bool app_myraidenii_test_product_release_inputs_ok = LIB_TRUE;
static lib_u32 app_myraidenii_test_product_release_inputs_count;
static lib_bool app_myraidenii_test_product_leave_bound;
static lib_bool app_myraidenii_test_product_destroy_fails;
static lib_bool app_myraidenii_test_product_release_fails;
static lib_bool app_myraidenii_test_product_executor_live;
static lib_i32 app_myraidenii_test_product_executor_releases;
static emulator_product_machine app_myraidenii_test_product_retained_machine;

lib_bool app_myraidenii_machine_release_inputs(emulator_machine *machine)
{
    lib_test_assert(machine == (emulator_machine *)(lib_uptr)5u);
    ++app_myraidenii_test_product_release_inputs_count;
    return app_myraidenii_test_product_release_inputs_ok;
}

lib_status app_myraidenii_machine_images_load(const char *anchor,
    const char *const paths[APP_MYRAIDENII_MACHINE_IMAGE_COUNT],
    app_myraidenii_machine_images **out_images)
{
    if (out_images == LIB_NULL || anchor == LIB_NULL || paths == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    ++app_myraidenii_test_product_image_load_count;
    lib_test_assert(lib_text_compare(anchor, "C:\\raiden\\nxvm.ini") == 0);
    for (lib_size index = 0u; index < APP_MYRAIDENII_MACHINE_IMAGE_COUNT; ++index)
        lib_test_assert(paths[index] != LIB_NULL && paths[index][0] != '\0');
    *out_images = app_myraidenii_test_product_image_status == LIB_STATUS_OK ?
        (app_myraidenii_machine_images *)(lib_uptr)1u : LIB_NULL;
    return app_myraidenii_test_product_image_status;
}

void app_myraidenii_machine_images_destroy(app_myraidenii_machine_images *images)
{
    if (images != LIB_NULL) ++app_myraidenii_test_product_image_destroy_count;
}

lib_status app_myraidenii_machine_images_board_config(const app_myraidenii_machine_images *images,
    app_myraidenii_core_board_config *out_config)
{
    if (images == LIB_NULL || out_config == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_config = (app_myraidenii_core_board_config){0};
    return LIB_STATUS_OK;
}

lib_status app_myraidenii_core_board_create(const app_myraidenii_core_board_config *config,
    app_myraidenii_core_board **out_board)
{
    if (config == LIB_NULL || out_board == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_board = app_myraidenii_test_product_board_status == LIB_STATUS_OK ?
        (app_myraidenii_core_board *)(lib_uptr)2u : LIB_NULL;
    app_myraidenii_test_product_executor_live = *out_board != LIB_NULL;
    return app_myraidenii_test_product_board_status;
}

lib_status app_myraidenii_core_board_release_machine(app_myraidenii_core_board *board)
{
    if (board != LIB_NULL && app_myraidenii_test_product_executor_live) {
        if (app_myraidenii_test_product_release_fails) return LIB_STATUS_IO_ERROR;
        app_myraidenii_test_product_executor_live = LIB_FALSE;
        ++app_myraidenii_test_product_executor_releases;
    }
    return LIB_STATUS_OK;
}

lib_status app_myraidenii_core_board_destroy(app_myraidenii_core_board *board)
{
    lib_test_assert(!app_myraidenii_test_product_executor_live);
    if (board != LIB_NULL) ++app_myraidenii_test_product_board_destroy_count;
    return LIB_STATUS_OK;
}

lib_status lib_audio_pcm_stream_create(const lib_audio_pcm_stream_options *options,
    lib_audio_pcm_stream **out_stream)
{
    if (options == LIB_NULL || out_stream == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    lib_test_assert(options->sample_rate == APP_MYRAIDENII_CORE_AUDIO_PCM_SAMPLE_RATE);
    lib_test_assert(options->channel_count == APP_MYRAIDENII_CORE_AUDIO_PCM_CHANNELS);
    *out_stream = app_myraidenii_test_product_stream_status == LIB_STATUS_OK ?
        (lib_audio_pcm_stream *)(lib_uptr)3u : LIB_NULL;
    return app_myraidenii_test_product_stream_status;
}

lib_status lib_audio_pcm_stream_destroy(lib_audio_pcm_stream **stream)
{
    if (stream == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (*stream != LIB_NULL) {
        ++app_myraidenii_test_product_stream_destroy_count;
        *stream = LIB_NULL;
    }
    return LIB_STATUS_OK;
}

lib_status app_myraidenii_machine_create(app_myraidenii_core_board *board, lib_audio_pcm_stream *stream,
    app_myraidenii_machine_context **out_machine)
{
    (void)stream;
    if (board == LIB_NULL || out_machine == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    *out_machine = app_myraidenii_test_product_machine_status == LIB_STATUS_OK ?
        (app_myraidenii_machine_context *)(lib_uptr)4u : LIB_NULL;
    return app_myraidenii_test_product_machine_status;
}

lib_status app_myraidenii_machine_destroy(app_myraidenii_machine_context **machine)
{
    if (machine == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    lib_test_assert(!app_myraidenii_test_product_executor_live);
    if (app_myraidenii_test_product_destroy_fails) return LIB_STATUS_IO_ERROR;
    if (*machine != LIB_NULL) {
        ++app_myraidenii_test_product_machine_destroy_count;
        *machine = LIB_NULL;
    }
    return LIB_STATUS_OK;
}

lib_status app_myraidenii_machine_driver_get(app_myraidenii_machine_context *machine,
    emulator_machine_driver *out_driver)
{
    if (machine == LIB_NULL || out_driver == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (app_myraidenii_test_product_driver_status != LIB_STATUS_OK) return app_myraidenii_test_product_driver_status;
    *out_driver = (emulator_machine_driver){.context = machine};
    return LIB_STATUS_OK;
}

lib_status emulator_product_monitor_format_window_titles(const char *name,
    char *running, lib_size running_capacity, char *paused, lib_size paused_capacity)
{
    if (name == LIB_NULL || running == LIB_NULL || paused == LIB_NULL ||
        running_capacity == 0u || paused_capacity == 0u)
        return LIB_STATUS_INVALID_ARGUMENT;
    lib_test_assert(lib_text_compare(name, APP_MYRAIDENII_PRODUCT_NAME) == 0);
    running[0] = '\0';
    paused[0] = '\0';
    return LIB_STATUS_OK;
}

lib_status emulator_product_monitor_format_window_status(const char *name,
    emulator_product_help_map hotkeys, char *text, lib_size capacity)
{
    if (name == LIB_NULL || text == LIB_NULL || capacity == 0u) return LIB_STATUS_INVALID_ARGUMENT;
    lib_test_assert(hotkeys.count == 8u && hotkeys.rows != LIB_NULL);
    lib_test_assert(lib_text_compare(hotkeys.rows[2].key, "W / A / S / D") == 0);
    lib_test_assert(lib_text_compare(hotkeys.rows[3].key, "J / K") == 0);
    text[0] = '\0';
    return LIB_STATUS_OK;
}

void emulator_product_monitor_provider_open(void *context,
    emulator_session_command_result *out_result)
{
    (void)context;
    if (out_result != LIB_NULL) *out_result = (emulator_session_command_result){0};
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

void kvm_base_hotkey_registry_initialize(kvm_base_hotkey_registry *registry)
{
    lib_test_assert(registry != LIB_NULL);
    *registry = (kvm_base_hotkey_registry){0};
}

lib_status kvm_base_hotkey_registry_register(kvm_base_hotkey_registry *registry,
    const kvm_base_hotkey_registration *binding)
{
    if (!registry || !binding || binding->key != LIB_KEY_ESCAPE || binding->on_release ||
        binding->modifiers != 0u || lib_text_compare((const char *)binding->identifier, "pause-toggle") != 0)
        return LIB_STATUS_INVALID_ARGUMENT;
    registry->count = 1u;
    return LIB_STATUS_OK;
}

lib_bool emulator_session_request_pause_toggle(emulator_session_machine_state state,
    emulator_session_request *out_request)
{
    if (out_request == LIB_NULL) return LIB_FALSE;
    *out_request = state == EMULATOR_SESSION_MACHINE_PAUSED ?
        EMULATOR_SESSION_REQUEST_RESUME : EMULATOR_SESSION_REQUEST_PAUSE;
    return state == EMULATOR_SESSION_MACHINE_RUNNING || state == EMULATOR_SESSION_MACHINE_PAUSED;
}

lib_bool emulator_product_monitor_request_lifecycle(
    const emulator_product_monitor_provider *provider,
    emulator_product_monitor_command command, emulator_session_machine_state state,
    emulator_session_command_result *out_result)
{
    if (provider == LIB_NULL || out_result == LIB_NULL) return LIB_FALSE;
    lib_test_assert(provider == app_myraidenii_test_product_expected_hotkey_provider);
    lib_test_assert((state == EMULATOR_SESSION_MACHINE_RUNNING &&
            command == EMULATOR_PRODUCT_MONITOR_COMMAND_PAUSE) ||
        (state == EMULATOR_SESSION_MACHINE_PAUSED &&
            command == EMULATOR_PRODUCT_MONITOR_COMMAND_RESUME));
    ++app_myraidenii_test_product_hotkey_count;
    out_result->request = command == EMULATOR_PRODUCT_MONITOR_COMMAND_PAUSE ?
        EMULATOR_SESSION_REQUEST_PAUSE : EMULATOR_SESSION_REQUEST_RESUME;
    return LIB_TRUE;
}

lib_i32 emulator_product_run(const emulator_product_definition *definition)
{
    emulator_session_options control = {0};

    app_myraidenii_test_product_hotkey_count = 0;
    lib_test_assert(definition != LIB_NULL);
    lib_test_assert(lib_text_compare(definition->banner, APP_MYRAIDENII_PRODUCT_BANNER) == 0);
    lib_test_assert(definition->machine.machine != LIB_NULL && definition->machine.bind != LIB_NULL &&
        definition->machine.destroy != LIB_NULL);
    lib_test_assert(definition->machine.bind(definition->machine.machine,
        (emulator_machine *)(lib_uptr)5u) == LIB_STATUS_OK);
    ++app_myraidenii_test_product_bind_count;
    if (app_myraidenii_test_product_leave_bound) {
        app_myraidenii_test_product_retained_machine = definition->machine;
        return 1;
    }
    if (definition->configure(definition->context,
            (emulator_machine *)(lib_uptr)5u, &control) != LIB_STATUS_OK) {
        lib_test_assert(definition->machine.bind(definition->machine.machine, LIB_NULL) == LIB_STATUS_OK);
        ++app_myraidenii_test_product_bind_count;
        lib_test_assert(definition->machine.destroy(definition->machine.machine) == LIB_STATUS_OK);
        return 1;
    }
    lib_test_assert(control.command.open == emulator_product_monitor_provider_open &&
        control.command.submit_line == emulator_product_monitor_provider_submit_line &&
        control.command.handle_hotkey != LIB_NULL);
    lib_test_assert(control.command.handle_window_close(control.command.context) ==
        EMULATOR_SESSION_REQUEST_PAUSE);
    app_myraidenii_test_product_expected_hotkey_provider = control.command.context;
    {
        emulator_session_command_result result = {0};
        lib_test_assert(control.command.handle_hotkey(control.command.context,
            EMULATOR_SESSION_MACHINE_RUNNING, (const lib_u8 *)"pause-toggle",
            &result) == LIB_TRUE && app_myraidenii_test_product_hotkey_count == 1 &&
            result.request == EMULATOR_SESSION_REQUEST_PAUSE);
        lib_test_assert(control.command.handle_hotkey(control.command.context,
            EMULATOR_SESSION_MACHINE_PAUSED, (const lib_u8 *)"pause-toggle",
            &result) == LIB_TRUE && app_myraidenii_test_product_hotkey_count == 2 &&
            result.request == EMULATOR_SESSION_REQUEST_RESUME);
    }
    {
        emulator_session_command_result result = {0};
        app_myraidenii_test_product_release_inputs_count = 0u;
        control.command.note_runtime(control.command.context, EMULATOR_SESSION_MACHINE_STOPPED,
            EMULATOR_SESSION_MACHINE_RUNNING, &result);
        lib_test_assert(app_myraidenii_test_product_release_inputs_count == 0u);
        control.command.note_runtime(control.command.context, EMULATOR_SESSION_MACHINE_PAUSED,
            EMULATOR_SESSION_MACHINE_RUNNING, &result);
        lib_test_assert(app_myraidenii_test_product_release_inputs_count == 1u && result.request == EMULATOR_SESSION_REQUEST_NONE);
        app_myraidenii_test_product_release_inputs_ok = LIB_FALSE;
        control.command.note_runtime(control.command.context, EMULATOR_SESSION_MACHINE_PAUSED,
            EMULATOR_SESSION_MACHINE_RUNNING, &result);
        lib_test_assert(app_myraidenii_test_product_release_inputs_count == 2u && result.request == EMULATOR_SESSION_REQUEST_STOP &&
            lib_text_compare(result.text, "Input reset failed; stopping machine.\r\n") == 0);
        app_myraidenii_test_product_release_inputs_ok = LIB_TRUE;
    }
    lib_test_assert(control.console_control && control.presentation.kvm.window.full_screen &&
        control.presentation.kvm.display == KVM_TYPES_SESSION_WINDOW);
    lib_test_assert(control.presentation.kvm.window.component.hotkeys.count == 1u &&
        control.presentation.kvm.console.hotkeys.count == 1u);
    lib_test_assert(definition->machine.bind(definition->machine.machine, LIB_NULL) == LIB_STATUS_OK);
    ++app_myraidenii_test_product_bind_count;
    if (app_myraidenii_test_product_destroy_fails || app_myraidenii_test_product_release_fails) {
        app_myraidenii_test_product_retained_machine = definition->machine;
        lib_test_assert(app_myraidenii_test_product_retained_machine.destroy(app_myraidenii_test_product_retained_machine.machine) == LIB_STATUS_IO_ERROR);
        return 1;
    }
    lib_test_assert(definition->machine.destroy(definition->machine.machine) == LIB_STATUS_OK);
    return 0;
}

static app_myraidenii_product_config app_myraidenii_test_product_composition_config(void)
{
    app_myraidenii_product_config config = {0};

    config.ini_path = "C:\\raiden\\nxvm.ini";
    for (lib_size index = 0u; index < APP_MYRAIDENII_MACHINE_IMAGE_COUNT; ++index)
        config.image_paths[index] = "image.bin";
    config.display = KVM_TYPES_SESSION_WINDOW;
    config.console_control = LIB_TRUE;
    config.initial_full_screen = LIB_TRUE;
    return config;
}

int main(void)
{
    app_myraidenii_product_config config = app_myraidenii_test_product_composition_config();

    lib_test_assert(app_myraidenii_product_run(&config, "stamp") == 0);
    lib_test_assert(app_myraidenii_test_product_image_destroy_count == 1 && app_myraidenii_test_product_machine_destroy_count == 1 &&
        app_myraidenii_test_product_board_destroy_count == 1 && app_myraidenii_test_product_bind_count == 2);
    app_myraidenii_test_product_image_status = LIB_STATUS_IO_ERROR;
    lib_test_assert(app_myraidenii_product_run(&config, "stamp") == 1);
    lib_test_assert(app_myraidenii_test_product_image_destroy_count == 1 && app_myraidenii_test_product_machine_destroy_count == 1 && app_myraidenii_test_product_board_destroy_count == 1);
    app_myraidenii_test_product_image_status = LIB_STATUS_OK;
    app_myraidenii_test_product_machine_status = LIB_STATUS_NO_MEMORY;
    lib_test_assert(app_myraidenii_product_run(&config, "stamp") == 1);
    lib_test_assert(app_myraidenii_test_product_image_destroy_count == 2 && app_myraidenii_test_product_stream_destroy_count == 1 && app_myraidenii_test_product_board_destroy_count == 2);
    app_myraidenii_test_product_machine_status = LIB_STATUS_OK;
    app_myraidenii_test_product_stream_status = LIB_STATUS_IO_ERROR;
    lib_test_assert(app_myraidenii_product_run(&config, "stamp") == 0);
    lib_test_assert(app_myraidenii_test_product_image_destroy_count == 3 && app_myraidenii_test_product_machine_destroy_count == 2 && app_myraidenii_test_product_board_destroy_count == 3);
    app_myraidenii_test_product_stream_status = LIB_STATUS_UNSUPPORTED;
    lib_test_assert(app_myraidenii_product_run(&config, "stamp") == 0);
    lib_test_assert(app_myraidenii_test_product_image_destroy_count == 4 && app_myraidenii_test_product_machine_destroy_count == 3 && app_myraidenii_test_product_board_destroy_count == 4);
    app_myraidenii_test_product_stream_status = LIB_STATUS_NO_MEMORY;
    lib_test_assert(app_myraidenii_product_run(&config, "stamp") == 1);
    lib_test_assert(app_myraidenii_test_product_image_destroy_count == 5 && app_myraidenii_test_product_machine_destroy_count == 3 && app_myraidenii_test_product_board_destroy_count == 5);
    app_myraidenii_test_product_stream_status = LIB_STATUS_OK;
    app_myraidenii_test_product_driver_status = LIB_STATUS_INTERNAL_ERROR;
    lib_test_assert(app_myraidenii_product_run(&config, "stamp") == 1);
    lib_test_assert(app_myraidenii_test_product_image_destroy_count == 6 && app_myraidenii_test_product_machine_destroy_count == 4 && app_myraidenii_test_product_board_destroy_count == 6);
    app_myraidenii_test_product_driver_status = LIB_STATUS_OK;
    app_myraidenii_test_product_leave_bound = LIB_TRUE;
    lib_test_assert(app_myraidenii_product_run(&config, "stamp") == 1);
    lib_test_assert(app_myraidenii_test_product_image_destroy_count == 7 && app_myraidenii_test_product_machine_destroy_count == 4 && app_myraidenii_test_product_board_destroy_count == 6);
    lib_test_assert(app_myraidenii_test_product_retained_machine.bind(app_myraidenii_test_product_retained_machine.machine, LIB_NULL) == LIB_STATUS_OK);
    lib_test_assert(app_myraidenii_test_product_retained_machine.destroy(app_myraidenii_test_product_retained_machine.machine) == LIB_STATUS_OK);
    lib_release(app_myraidenii_test_product_retained_machine.machine);
    app_myraidenii_test_product_leave_bound = LIB_FALSE;
    app_myraidenii_test_product_destroy_fails = LIB_TRUE;
    lib_test_assert(app_myraidenii_product_run(&config, "stamp") == 1);
    lib_test_assert(app_myraidenii_test_product_image_destroy_count == 8 && app_myraidenii_test_product_machine_destroy_count == 5 && app_myraidenii_test_product_board_destroy_count == 7);
    app_myraidenii_test_product_destroy_fails = LIB_FALSE;
    lib_test_assert(app_myraidenii_test_product_retained_machine.destroy(app_myraidenii_test_product_retained_machine.machine) == LIB_STATUS_OK);
    lib_release(app_myraidenii_test_product_retained_machine.machine);
    config.display = KVM_TYPES_SESSION_CONSOLE;
    lib_test_assert(app_myraidenii_product_run(&config, "stamp") == 1);
    lib_test_assert(app_myraidenii_test_product_image_load_count == 9 && app_myraidenii_test_product_image_destroy_count == 8 &&
        app_myraidenii_test_product_machine_destroy_count == 6 && app_myraidenii_test_product_board_destroy_count == 8);
    lib_test_assert(app_myraidenii_test_product_executor_releases == 8);
    config.display = KVM_TYPES_SESSION_WINDOW;
    app_myraidenii_test_product_release_fails = LIB_TRUE;
    lib_test_assert(app_myraidenii_product_run(&config, "stamp") == 1);
    lib_test_assert(app_myraidenii_test_product_executor_live && app_myraidenii_test_product_machine_destroy_count == 6 && app_myraidenii_test_product_board_destroy_count == 8);
    app_myraidenii_test_product_release_fails = LIB_FALSE;
    lib_test_assert(app_myraidenii_test_product_retained_machine.destroy(app_myraidenii_test_product_retained_machine.machine) == LIB_STATUS_OK);
    lib_test_assert(app_myraidenii_test_product_executor_releases == 9 && app_myraidenii_test_product_machine_destroy_count == 7 && app_myraidenii_test_product_board_destroy_count == 9);
    lib_release(app_myraidenii_test_product_retained_machine.machine);
    lib_test_assert(app_myraidenii_product_run(&config, "stamp") == 0);
    lib_test_assert(app_myraidenii_test_product_executor_releases == 10 && app_myraidenii_test_product_machine_destroy_count == 8 && app_myraidenii_test_product_board_destroy_count == 10);
    return 0;
}
