#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "dll-raidenii/product/composition_interface.h"

#include "emulator/product/composition_interface.h"
#include "emulator/product/monitor_interface.h"
#include "kvm/base/hotkey_interface.h"
#include "lib/audio/pcm/stream_interface.h"
#include "dll-raidenii/core/audio_interface.h"
#include "dll-raidenii/core/board_interface.h"
#include "dll-raidenii/machine/configuration_interface.h"
#include "dll-raidenii/machine/driver_interface.h"
#include "lib/types/file_interface.h"

typedef struct dll_raidenii_product_composition {
    dll_raidenii_core_board *board;
    dll_raidenii_machine_context *machine;
    lib_audio_pcm_stream *pending_stream;
    emulator_machine *emulator;
    emulator_machine_driver driver;
    emulator_product_monitor_provider monitor;
} dll_raidenii_product_composition;

/* These host bindings are Product policy (L1).  Machine alone translates the
 * resulting ordinary KVM events into active-low board controls. */
static const emulator_product_help_row dll_raidenii_product_hotkeys[] = {
    {"Arrow keys", "Player 1 move"},
    {"Z / X", "Player 1 fire / bomb"},
    {"W / A / S / D", "Player 2 move"},
    {"J / K", "Player 2 fire / bomb"},
    {"1 / 2", "Player 1 / 2 start"},
    {"5 / 6", "Player 1 / 2 coin"},
    {"F2", "service"},
    {"Esc", "pause or resume"}
};

static emulator_session_request dll_raidenii_product_handle_window_close(void *context)
{
    (void)context;
    return EMULATOR_SESSION_REQUEST_PAUSE;
}

static void dll_raidenii_product_note_runtime(void *opaque,
    emulator_session_machine_state prior, emulator_session_machine_state completed,
    emulator_session_command_result *out_result)
{
    emulator_product_monitor_provider *monitor = opaque;
    dll_raidenii_product_composition *composition = monitor == LIB_NULL ? LIB_NULL : monitor->context;

    emulator_product_monitor_provider_note_runtime(opaque, prior, completed, out_result);
    if (composition != LIB_NULL && out_result != LIB_NULL &&
        prior == EMULATOR_SESSION_MACHINE_PAUSED && completed == EMULATOR_SESSION_MACHINE_RUNNING &&
        !dll_raidenii_machine_release_inputs(composition->emulator)) {
        lib_memory_copy(out_result->text, "Input reset failed; stopping machine.\r\n",
            sizeof("Input reset failed; stopping machine.\r\n"));
        out_result->request = EMULATOR_SESSION_REQUEST_STOP;
    }
}

static lib_status dll_raidenii_product_destroy_machine(void *opaque)
{
    dll_raidenii_product_composition *composition = opaque;
    lib_status status;

    if (composition == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    status = dll_raidenii_core_board_release_machine(composition->board);
    if (status != LIB_STATUS_OK) return status;
    status = dll_raidenii_machine_destroy(&composition->machine);
    if (status != LIB_STATUS_OK) return status;
    if (composition->pending_stream != LIB_NULL) {
        status = lib_audio_pcm_stream_destroy(&composition->pending_stream);
        if (status != LIB_STATUS_OK) return status;
    }
    status = dll_raidenii_core_board_destroy(composition->board);
    if (status == LIB_STATUS_OK) composition->board = LIB_NULL;
    return status;
}

static lib_status dll_raidenii_product_bind_machine(void *opaque,
    emulator_machine *emulator)
{
    dll_raidenii_product_composition *composition = opaque;

    if (composition == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    composition->emulator = emulator;
    return LIB_STATUS_OK;
}

static lib_status dll_raidenii_product_configure(void *opaque,
    emulator_machine *emulator, emulator_session_command_provider *command,
    kvm_base_hotkey_registry *hotkeys)
{
    dll_raidenii_product_composition *composition = opaque;

    (void)emulator;
    composition->monitor = (emulator_product_monitor_provider){
        .context = composition,
        .hotkeys = {dll_raidenii_product_hotkeys,
            sizeof(dll_raidenii_product_hotkeys) / sizeof(dll_raidenii_product_hotkeys[0])}};
    (void)hotkeys;
    *command = (emulator_session_command_provider){
        .context = &composition->monitor,
        .reject_line = emulator_product_monitor_provider_reject_line,
        .submit_line = emulator_product_monitor_provider_submit_line,
        .handle_window_close = dll_raidenii_product_handle_window_close,
        .note_runtime = dll_raidenii_product_note_runtime};
    return LIB_STATUS_OK;
}

static lib_status dll_raidenii_product_construct(dll_raidenii_product_composition *composition,
    const dll_raidenii_product_config *config)
{
    dll_raidenii_machine_images *images = LIB_NULL;
    dll_raidenii_core_board_config board_config;
    lib_status status;

    status = dll_raidenii_machine_images_load(config->directory, config->image_paths, &images);
    if (status == LIB_STATUS_OK)
        status = dll_raidenii_machine_images_board_config(images, &board_config);
    if (status == LIB_STATUS_OK)
        status = dll_raidenii_core_board_create(&board_config, &composition->board);
    dll_raidenii_machine_images_destroy(images);
    if (status != LIB_STATUS_OK) return status;
    status = lib_audio_pcm_stream_create(&(lib_audio_pcm_stream_options){
        .sample_rate = DLL_RAIDENII_CORE_AUDIO_PCM_SAMPLE_RATE,
        .channel_count = DLL_RAIDENII_CORE_AUDIO_PCM_CHANNELS}, &composition->pending_stream);
    if (status == LIB_STATUS_IO_ERROR || status == LIB_STATUS_UNSUPPORTED)
        status = LIB_STATUS_OK;
    if (status == LIB_STATUS_OK) {
        status = dll_raidenii_machine_create(composition->board, composition->pending_stream,
            &composition->machine);
        if (status == LIB_STATUS_OK) composition->pending_stream = LIB_NULL;
    }
    if (status == LIB_STATUS_OK)
        status = dll_raidenii_machine_driver_get(composition->machine, &composition->driver);
    if (status != LIB_STATUS_OK) {
        lib_status cleanup_status = dll_raidenii_product_destroy_machine(composition);

        return cleanup_status == LIB_STATUS_OK ? status : cleanup_status;
    }
    return LIB_STATUS_OK;
}

lib_i32 dll_raidenii_product_run(const dll_raidenii_product_config *config, const nxvm_backend_product *product)
{
    dll_raidenii_product_composition *composition;
    lib_i32 result = 1;
    lib_status status;

    if (config == LIB_NULL) return 1;
    composition = lib_allocate_zero(1u, sizeof(*composition));
    if (composition == LIB_NULL) {
        lib_c_fprintf(lib_c_stderr, "Cannot allocate machine composition.\n");
        return 1;
    }
    status = dll_raidenii_product_construct(composition, config);
    if (status == LIB_STATUS_OK) {
        result = product->run(product->host, &(nxvm_backend_definition){
            .prefer_monitor = LIB_TRUE, .pause_key = LIB_KEY_ESCAPE,
            .machine = &(emulator_product_machine){
                .machine = composition,
                .driver = composition->driver,
                .bind = dll_raidenii_product_bind_machine,
                .destroy = dll_raidenii_product_destroy_machine},
            .context = composition,
            .configure = dll_raidenii_product_configure});
    } else lib_c_fprintf(lib_c_stderr,
        "Cannot initialize machine or ROM images (status %d); check ROM paths and identities.\n",
        (int)status);
    /* A failed shared shutdown retains the binding and may retain a worker.
     * Keep its callback context and private machine alive until process exit. */
    if (composition->emulator != LIB_NULL) return 1;
    if ((composition->machine != LIB_NULL || composition->board != LIB_NULL) &&
        dll_raidenii_product_destroy_machine(composition) != LIB_STATUS_OK)
        return 1;
    lib_release(composition);
    return result;
}
