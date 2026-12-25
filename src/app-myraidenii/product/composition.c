#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "app-myraidenii/product/composition_interface.h"

#include "emulator/product/composition_interface.h"
#include "emulator/product/monitor_interface.h"
#include "kvm/base/hotkey_interface.h"
#include "lib/audio/pcm/stream_interface.h"
#include "app-myraidenii/core/audio_interface.h"
#include "app-myraidenii/core/board_interface.h"
#include "app-myraidenii/machine/configuration_interface.h"
#include "app-myraidenii/machine/driver_interface.h"
#include "app-myraidenii/product/version_interface.h"
#include "lib/types/file_interface.h"

enum {
    APP_MYRAIDENII_PRODUCT_WINDOW_TITLE_CAPACITY = 256u
};

typedef struct app_myraidenii_product_composition {
    const app_myraidenii_product_config *config;
    app_myraidenii_core_board *board;
    app_myraidenii_machine_context *machine;
    lib_audio_pcm_stream *pending_stream;
    emulator_machine *emulator;
    emulator_machine_driver driver;
    emulator_product_monitor_provider monitor;
    char running_window_title[APP_MYRAIDENII_PRODUCT_WINDOW_TITLE_CAPACITY];
    char paused_window_title[APP_MYRAIDENII_PRODUCT_WINDOW_TITLE_CAPACITY];
    char graphics_console_status[EMULATOR_SESSION_TEXT_CAPACITY];
} app_myraidenii_product_composition;

/* These host bindings are Product policy (L1).  Machine alone translates the
 * resulting ordinary KVM events into active-low board controls. */
static const emulator_product_help_row app_myraidenii_product_hotkeys[] = {
    {"Arrow keys", "Player 1 move"},
    {"Z / X", "Player 1 fire / bomb"},
    {"W / A / S / D", "Player 2 move"},
    {"J / K", "Player 2 fire / bomb"},
    {"1 / 2", "Player 1 / 2 start"},
    {"5 / 6", "Player 1 / 2 coin"},
    {"F2", "service"},
    {"Esc", "pause or resume"}
};

static emulator_session_request app_myraidenii_product_handle_window_close(void *context)
{
    (void)context;
    return EMULATOR_SESSION_REQUEST_PAUSE;
}

static lib_bool app_myraidenii_product_handle_hotkey(void *opaque,
    emulator_session_machine_state state, const lib_u8 *identifier,
    emulator_session_command_result *out_result)
{
    emulator_product_monitor_provider *monitor = opaque;
    emulator_session_request request;

    if (monitor == LIB_NULL || identifier == LIB_NULL || out_result == LIB_NULL ||
        lib_text_compare((const char *)identifier, "pause-toggle") != 0)
        return LIB_FALSE;
    if (!emulator_session_request_pause_toggle(state, &request))
        request = EMULATOR_SESSION_REQUEST_PAUSE;
    return emulator_product_monitor_request_lifecycle(monitor,
        request == EMULATOR_SESSION_REQUEST_RESUME ?
            EMULATOR_PRODUCT_MONITOR_COMMAND_RESUME :
            EMULATOR_PRODUCT_MONITOR_COMMAND_PAUSE,
        state, out_result);
}

static void app_myraidenii_product_note_runtime(void *opaque,
    emulator_session_machine_state prior, emulator_session_machine_state completed,
    emulator_session_command_result *out_result)
{
    emulator_product_monitor_provider *monitor = opaque;
    app_myraidenii_product_composition *composition = monitor == LIB_NULL ? LIB_NULL : monitor->context;

    emulator_product_monitor_provider_note_runtime(opaque, prior, completed, out_result);
    if (composition != LIB_NULL && out_result != LIB_NULL &&
        prior == EMULATOR_SESSION_MACHINE_PAUSED && completed == EMULATOR_SESSION_MACHINE_RUNNING &&
        !app_myraidenii_machine_release_inputs(composition->emulator)) {
        lib_memory_copy(out_result->text, "Input reset failed; stopping machine.\r\n",
            sizeof("Input reset failed; stopping machine.\r\n"));
        out_result->request = EMULATOR_SESSION_REQUEST_STOP;
    }
}

static lib_status app_myraidenii_product_destroy_machine(void *opaque)
{
    app_myraidenii_product_composition *composition = opaque;
    lib_status status;

    if (composition == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    status = app_myraidenii_core_board_release_machine(composition->board);
    if (status != LIB_STATUS_OK) return status;
    status = app_myraidenii_machine_destroy(&composition->machine);
    if (status != LIB_STATUS_OK) return status;
    if (composition->pending_stream != LIB_NULL) {
        status = lib_audio_pcm_stream_destroy(&composition->pending_stream);
        if (status != LIB_STATUS_OK) return status;
    }
    status = app_myraidenii_core_board_destroy(composition->board);
    if (status == LIB_STATUS_OK) composition->board = LIB_NULL;
    return status;
}

static lib_status app_myraidenii_product_bind_machine(void *opaque,
    emulator_machine *emulator)
{
    app_myraidenii_product_composition *composition = opaque;

    if (composition == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    composition->emulator = emulator;
    return LIB_STATUS_OK;
}

static lib_status app_myraidenii_product_configure(void *opaque,
    emulator_machine *emulator, emulator_session_options *out_options)
{
    app_myraidenii_product_composition *composition = opaque;

    if (composition == LIB_NULL || emulator == LIB_NULL || out_options == LIB_NULL ||
        composition->config == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    if (composition->config->display != KVM_TYPES_SESSION_WINDOW)
        return LIB_STATUS_UNSUPPORTED;
    composition->monitor = (emulator_product_monitor_provider){
        .context = composition,
        .hotkeys = {app_myraidenii_product_hotkeys,
            sizeof(app_myraidenii_product_hotkeys) / sizeof(app_myraidenii_product_hotkeys[0])}};
    *out_options = (emulator_session_options){
        .console_control = composition->config->console_control,
        .command = {
            .context = &composition->monitor,
            .open = emulator_product_monitor_provider_open,
            .reject_line = emulator_product_monitor_provider_reject_line,
            .submit_line = emulator_product_monitor_provider_submit_line,
            .handle_window_close = app_myraidenii_product_handle_window_close,
            .handle_hotkey = app_myraidenii_product_handle_hotkey,
            .note_runtime = app_myraidenii_product_note_runtime}};

    kvm_base_hotkey_registry hotkeys;
    lib_status status;

    status = emulator_product_monitor_format_window_titles(APP_MYRAIDENII_PRODUCT_NAME,
        composition->running_window_title, sizeof(composition->running_window_title),
        composition->paused_window_title, sizeof(composition->paused_window_title));
    if (status != LIB_STATUS_OK) return status;
    status = emulator_product_monitor_format_window_status(APP_MYRAIDENII_PRODUCT_NAME,
        (emulator_product_help_map){app_myraidenii_product_hotkeys,
            sizeof(app_myraidenii_product_hotkeys) / sizeof(app_myraidenii_product_hotkeys[0])},
        composition->graphics_console_status,
        sizeof(composition->graphics_console_status));
    if (status != LIB_STATUS_OK) return status;
    kvm_base_hotkey_registry_initialize(&hotkeys);
    if (kvm_base_hotkey_registry_register(&hotkeys,
        &(kvm_base_hotkey_registration){LIB_KEY_ESCAPE, 0u, "pause-toggle", LIB_FALSE}) != LIB_STATUS_OK)
        return LIB_STATUS_INTERNAL_ERROR;
    out_options->presentation = (emulator_session_presentation_options){
        .kvm = {.window.component.hotkeys = hotkeys, .console.hotkeys = hotkeys},
        .running_window_title = composition->running_window_title,
        .paused_window_title = composition->paused_window_title,
        .graphics_console_status_text = composition->graphics_console_status};
    return LIB_STATUS_OK;
}

static lib_status app_myraidenii_product_construct(app_myraidenii_product_composition *composition)
{
    const char *paths[APP_MYRAIDENII_MACHINE_IMAGE_COUNT];
    app_myraidenii_machine_images *images = LIB_NULL;
    app_myraidenii_core_board_config board_config;
    lib_status status;

    if (composition == LIB_NULL || composition->config == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    for (lib_size index = 0u; index < APP_MYRAIDENII_MACHINE_IMAGE_COUNT; ++index)
        paths[index] = (const char *)composition->config->image_paths[index];
    status = app_myraidenii_machine_images_load((const char *)composition->config->ini_directory,
        paths, &images);
    if (status == LIB_STATUS_OK)
        status = app_myraidenii_machine_images_board_config(images, &board_config);
    if (status == LIB_STATUS_OK)
        status = app_myraidenii_core_board_create(&board_config, &composition->board);
    app_myraidenii_machine_images_destroy(images);
    if (status != LIB_STATUS_OK) return status;
    status = lib_audio_pcm_stream_create(&(lib_audio_pcm_stream_options){
        .sample_rate = APP_MYRAIDENII_CORE_AUDIO_PCM_SAMPLE_RATE,
        .channel_count = APP_MYRAIDENII_CORE_AUDIO_PCM_CHANNELS}, &composition->pending_stream);
    if (status == LIB_STATUS_IO_ERROR || status == LIB_STATUS_UNSUPPORTED)
        status = LIB_STATUS_OK;
    if (status == LIB_STATUS_OK) {
        status = app_myraidenii_machine_create(composition->board, composition->pending_stream,
            &composition->machine);
        if (status == LIB_STATUS_OK) composition->pending_stream = LIB_NULL;
    }
    if (status == LIB_STATUS_OK)
        status = app_myraidenii_machine_driver_get(composition->machine, &composition->driver);
    if (status != LIB_STATUS_OK) {
        lib_status cleanup_status = app_myraidenii_product_destroy_machine(composition);

        return cleanup_status == LIB_STATUS_OK ? status : cleanup_status;
    }
    return LIB_STATUS_OK;
}

lib_i32 app_myraidenii_product_run(const app_myraidenii_product_config *config, const char *build_timestamp)
{
    app_myraidenii_product_composition *composition;
    lib_i32 result = 1;
    lib_status status;

    if (config == LIB_NULL) return 1;
    if (config->display != KVM_TYPES_SESSION_WINDOW) {
        lib_c_fprintf(lib_c_stderr, "Console display is not supported; set display=window in myraidenii.ini.\n");
        return 1;
    }
    composition = lib_allocate_zero(1u, sizeof(*composition));
    if (composition == LIB_NULL) {
        lib_c_fprintf(lib_c_stderr, "Cannot allocate machine composition.\n");
        return 1;
    }
    composition->config = config;
    status = app_myraidenii_product_construct(composition);
    if (status == LIB_STATUS_OK) {
        result = emulator_product_run(&(emulator_product_definition){
            .build_timestamp = build_timestamp,
            .banner = APP_MYRAIDENII_PRODUCT_BANNER,
            .machine = {
                .machine = composition,
                .driver = composition->driver,
                .bind = app_myraidenii_product_bind_machine,
                .destroy = app_myraidenii_product_destroy_machine},
            .context = composition,
            .configure = app_myraidenii_product_configure});
    } else lib_c_fprintf(lib_c_stderr,
        "Cannot initialize machine or ROM images (status %d); check ROM paths and identities.\n",
        (int)status);
    /* A failed shared shutdown retains the binding and may retain a worker.
     * Keep its callback context and private machine alive until process exit. */
    if (composition->emulator != LIB_NULL) return 1;
    if ((composition->machine != LIB_NULL || composition->board != LIB_NULL) &&
        app_myraidenii_product_destroy_machine(composition) != LIB_STATUS_OK)
        return 1;
    lib_release(composition);
    return result;
}
