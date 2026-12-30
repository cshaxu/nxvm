#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "product/composition.h"

#include "product/command_interface.h"
#include "emulator/product/composition_interface.h"
#include "emulator/product/monitor_interface.h"
#include "emulator/machine/machine_interface.h"
#include "emulator/session/session_interface.h"
#include "machine/driver_interface.h"
#include "kvm/base/hotkey_interface.h"
#include "lib/storage/medium_interface.h"
#include "lib/types/file_interface.h"

#define DLL_NES_PRODUCT_COMPOSITION_WINDOW_TITLE_CAPACITY 256u

typedef struct dll_nes_product_composition
{
    dll_nes_machine_driver *driver;
    dll_nes_product_command_context command;
    lib_u8 startup_rom_path[DLL_NES_PRODUCT_CONFIG_PATH_CAPACITY];
    lib_u8 battery_path[DLL_NES_PRODUCT_CONFIG_PATH_CAPACITY];
    lib_u8 running_window_title[DLL_NES_PRODUCT_COMPOSITION_WINDOW_TITLE_CAPACITY];
    lib_u8 paused_window_title[DLL_NES_PRODUCT_COMPOSITION_WINDOW_TITLE_CAPACITY];
    lib_u8 graphics_console_status[EMULATOR_SESSION_TEXT_CAPACITY];
    const nxvm_backend_product *product;
    lib_bool console_control;
    kvm_types_session_selection display;
    lib_bool initial_full_screen;
} dll_nes_product_composition;

static lib_bool dll_nes_product_battery_path(const lib_u8 *rom_path, lib_u8 *out_path,
                                 lib_size capacity)
{
    const lib_u8 *cursor;
    const lib_u8 *extension = LIB_NULL;
    lib_size length;

    if (rom_path == LIB_NULL || out_path == LIB_NULL || capacity < 5u)
        return LIB_FALSE;
    cursor = rom_path;
    while (*cursor != '\0')
    {
        if (*cursor == '/' || *cursor == '\\')
            extension = LIB_NULL;
        else if (*cursor == '.')
            extension = cursor;
        ++cursor;
    }
    length = extension == LIB_NULL ? (lib_size)(cursor - rom_path) : (lib_size)(extension - rom_path);
    if (length == 0u || length + sizeof(".sav") > capacity)
        return LIB_FALSE;
    lib_memory_copy(out_path, rom_path, length);
    lib_memory_copy(out_path + length, ".sav", sizeof(".sav"));
    return LIB_TRUE;
}

static lib_status dll_nes_product_composition_save_battery(dll_nes_product_composition *composition)
{
    lib_status status = LIB_STATUS_OK;

    if (composition->battery_path[0] != '\0')
        status = dll_nes_machine_driver_save_battery_ram(composition->driver,
                                              (const char *)composition->battery_path);
    if (status != LIB_STATUS_OK)
        lib_c_fprintf(lib_c_stderr, "Cannot save battery RAM: %s\n",
                      (const char *)composition->battery_path);
    return status;
}

static lib_bool dll_nes_product_composition_set_media(void *opaque, const char *path)
{
    dll_nes_product_composition *composition = opaque;
    lib_u8 battery_path[DLL_NES_PRODUCT_CONFIG_PATH_CAPACITY] = {0};
    emulator_machine *machine = composition == LIB_NULL ? LIB_NULL : composition->command.machine;
    emulator_machine_state state;

    if (machine == LIB_NULL)
        return LIB_FALSE;
    state = emulator_machine_state_get(machine);
    if (state != EMULATOR_MACHINE_STOPPED && state != EMULATOR_MACHINE_PAUSED)
        return LIB_FALSE;
    if (path != LIB_NULL && !dll_nes_product_battery_path((const lib_u8 *)path, battery_path,
                                              sizeof(battery_path)))
        return LIB_FALSE;
    if (dll_nes_product_composition_save_battery(composition) != LIB_STATUS_OK)
        return LIB_FALSE;
    if (!emulator_machine_set_removable_media(machine, path,
                                              LIB_STORAGE_MEDIUM_READONLY))
        return LIB_FALSE;
    lib_memory_copy(composition->battery_path, battery_path, sizeof(battery_path));
    if (path != LIB_NULL)
        (void)dll_nes_machine_driver_load_battery_ram(composition->driver,
                                           (const char *)composition->battery_path);
    return LIB_TRUE;
}

static void dll_nes_product_composition_note_runtime(void *opaque, emulator_session_machine_state prior,
    emulator_session_machine_state completed, emulator_session_command_result *result)
{
    dll_nes_product_command_context *command = opaque;
    dll_nes_product_composition *composition = command->media_context;
    if (completed == EMULATOR_SESSION_MACHINE_PAUSED ||
        completed == EMULATOR_SESSION_MACHINE_STOPPED ||
        completed == EMULATOR_SESSION_MACHINE_ERROR)
        dll_nes_machine_driver_request_input_reset(composition->driver);
    dll_nes_product_command_note_runtime(command, prior, completed, result);
}

static lib_status dll_nes_product_composition_destroy_machine(void *opaque)
{
    dll_nes_product_composition *composition = opaque;
    lib_status status;

    if (composition == LIB_NULL || composition->driver == LIB_NULL)
        return LIB_STATUS_INVALID_STATE;
    status = dll_nes_product_composition_save_battery(composition);
    if (status != LIB_STATUS_OK)
        return status;
    status = dll_nes_machine_driver_destroy(composition->driver);
    if (status == LIB_STATUS_OK)
        lib_release(composition);
    return status;
}

static lib_status dll_nes_product_composition_bind_machine(void *opaque,
                                               emulator_machine *machine)
{
    dll_nes_product_composition *composition = opaque;

    if (composition == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    /* NULL is the ordered teardown revoke of this non-owning link. */
    composition->command.machine = machine;
    return LIB_STATUS_OK;
}

static lib_status dll_nes_product_composition_configure(void *opaque,
    emulator_machine *machine, emulator_session_options *out_options)
{
    dll_nes_product_composition *composition = opaque;

    if (composition == LIB_NULL || machine == LIB_NULL || out_options == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    if (composition->command.cartridge_present &&
        !dll_nes_product_composition_set_media(composition,
                                   (const char *)composition->startup_rom_path))
        return LIB_STATUS_IO_ERROR;
    dll_nes_product_command_initialize(&composition->command, machine,
                           composition->command.cartridge_present);
    composition->command.speed_context = composition->driver;
    composition->command.get_turbo = dll_nes_machine_driver_get_turbo;
    composition->command.set_turbo = dll_nes_machine_driver_set_turbo;
    /* Session omits the initial STOPPED notification. */
    dll_nes_machine_driver_request_input_reset(composition->driver);
    composition->command.media_context = composition;
    composition->command.set_media = dll_nes_product_composition_set_media;
    *out_options = (emulator_session_options){
        .console_control = composition->console_control,
        .command = {
            .context = &composition->command.monitor,
            .open = emulator_product_monitor_provider_open,
            .reject_line = emulator_product_monitor_provider_reject_line,
            .submit_line = dll_nes_product_command_submit_line,
            .handle_window_close = dll_nes_product_command_handle_window_close,
            .handle_hotkey = dll_nes_product_command_handle_hotkey,
            .note_runtime = dll_nes_product_composition_note_runtime}};

    composition->product->show_machine(composition->product->machine, LIB_FALSE);
    kvm_base_hotkey_registry hotkeys;

    kvm_base_hotkey_registry_initialize(&hotkeys);
    if (kvm_base_hotkey_registry_register(&hotkeys,
        &(kvm_base_hotkey_registration){LIB_KEY_ESCAPE, 0u, "pause-toggle", LIB_FALSE}) != LIB_STATUS_OK)
        return LIB_STATUS_INTERNAL_ERROR;
    if (emulator_product_monitor_format_window_titles(composition->product->name,
            (char *)composition->running_window_title,
            sizeof(composition->running_window_title),
            (char *)composition->paused_window_title,
            sizeof(composition->paused_window_title)) != LIB_STATUS_OK ||
        emulator_product_monitor_format_window_status(composition->product->name, composition->command.monitor.hotkeys,
            (char *)composition->graphics_console_status,
            sizeof(composition->graphics_console_status)) != LIB_STATUS_OK)
        return LIB_STATUS_LIMIT_EXCEEDED;
    out_options->presentation = (emulator_session_presentation_options){
        .kvm = {.display = composition->display, .window.full_screen = composition->initial_full_screen,
                .window.component.hotkeys = hotkeys, .console.hotkeys = hotkeys},
        .running_window_title = (const char *)composition->running_window_title,
        .paused_window_title = (const char *)composition->paused_window_title,
        .graphics_console_status_text = (const char *)composition->graphics_console_status};
    return LIB_STATUS_OK;
}

lib_i32 dll_nes_product_composition_run(const dll_nes_product_startup_config *config, const nxvm_backend_product *product)
{
    dll_nes_product_composition *composition;
    emulator_machine_driver emulator_driver;

    if (config == LIB_NULL)
        return 1;
    composition = lib_allocate_zero(1u, sizeof(*composition));
    if (composition == LIB_NULL)
        return 1;
    if (dll_nes_machine_driver_create(&composition->driver, &(dll_nes_machine_driver_options){
                                                     .text_output = config->display ==
                                                                    KVM_TYPES_SESSION_CONSOLE,
                                                     .audio_enabled = LIB_TRUE}) != LIB_STATUS_OK)
    {
        lib_release(composition);
        return 1;
    }
    if (dll_nes_machine_driver_make_driver(composition->driver, &emulator_driver) != LIB_STATUS_OK)
    {
        (void)dll_nes_product_composition_destroy_machine(composition);
        return 1;
    }
    composition->command.cartridge_present = config->rom_path[0] != '\0';
    composition->product = product;
    composition->console_control = config->console_control;
    composition->display = config->display;
    composition->initial_full_screen = config->initial_full_screen;
    if (composition->command.cartridge_present)
        lib_memory_copy(composition->startup_rom_path, config->rom_path,
                        lib_text_length((const char *)config->rom_path) + 1u);
    /* From here only the ordered destroy callback may release the context.
     * Failed executor shutdown can leave it borrowed after run returns. */
    return emulator_product_run(&(emulator_product_definition){
        .build_timestamp = product->build_timestamp,
        .banner = product->banner,
        .machine = {
            .machine = composition,
            .driver = emulator_driver,
            .bind = dll_nes_product_composition_bind_machine,
            .destroy = dll_nes_product_composition_destroy_machine},
        .context = composition,
        .configure = dll_nes_product_composition_configure});
}
