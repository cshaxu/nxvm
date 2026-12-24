#include "lib/types/text_interface.h"
#include "lib/types/file_interface.h"
#include "kvm/base/hotkey_interface.h"
#include "emulator/product/composition_interface.h"
#include "ibmpc-product/entry_interface.h"

struct fixture_product { lib_bool live; };

static struct fixture_product fixture;
static lib_u32 failure;
static lib_u32 created;
static lib_u32 destroyed;
static lib_u32 disposed, title_calls, status_calls;
static lib_u32 extension_calls, provider_calls;
static const char *received_banner;
static const emulator_product_help_row fixture_hotkey = {"Ctrl+Alt+W", "fixture hotkey"};

static lib_status fixture_bind(void *machine, emulator_machine *emulator)
{
    (void)machine;
    (void)emulator;
    return LIB_STATUS_OK;
}

static lib_status fixture_destroy(void *machine)
{
    (void)machine;
    ++destroyed;
    return LIB_STATUS_OK;
}

static lib_status fixture_extensions(emulator_product_machine *machine,
    ibmpc_product_extensions *extensions)
{
    ++extension_calls;
    if (machine->machine != &fixture || failure == 5u) return LIB_STATUS_INVALID_ARGUMENT;
    extensions->command.context = &fixture;
    extensions->hotkey.context = &fixture;
    return LIB_STATUS_OK;
}

lib_bool ibmpc_product_hotkey_dispatch(ibmpc_product_hotkey_context *hotkey,
    emulator_product_monitor_provider *monitor, emulator_session_machine_state state,
    const lib_u8 *identifier, emulator_session_command_result *out)
{
    (void)state;
    (void)identifier;
    (void)out;
    return hotkey->registry.count == 1u && monitor->hotkeys.rows == &fixture_hotkey;
}

lib_status ibmpc_product_hotkey_configure(ibmpc_product_hotkey_context *hotkey,
    emulator_product_monitor_provider *monitor)
{
    ++provider_calls;
    if (hotkey->machine != (emulator_machine *)&fixture ||
        hotkey->extensions.context != (extension_calls ? &fixture : LIB_NULL))
        return LIB_STATUS_INVALID_ARGUMENT;
    monitor->hotkeys = (emulator_product_help_map){&fixture_hotkey, 1u};
    hotkey->registry.count = 1u;
    hotkey->registry.entries[0].key = 'W';
    return failure == 3u ? LIB_STATUS_INTERNAL_ERROR : LIB_STATUS_OK;
}

lib_status ibmpc_product_command_initialize(ibmpc_product_command_context *command,
    emulator_product_monitor_provider *monitor, emulator_session_command_provider *provider)
{
    emulator_session_command_result out;
    if (monitor->context != command || provider->context != monitor ||
        command->machine != (emulator_machine *)&fixture ||
        command->extensions.context != (extension_calls ? &fixture : LIB_NULL) ||
        !provider->handle_hotkey || !provider->handle_window_close ||
        !provider->handle_hotkey(provider->context, EMULATOR_SESSION_MACHINE_RUNNING,
            (const lib_u8 *)"fixture", &out))
        return LIB_STATUS_INVALID_ARGUMENT;
    if (failure == 4u) return LIB_STATUS_INVALID_STATE;
    return LIB_STATUS_OK;
}

static emulator_session_machine_state app_mapping(void *context, emulator_machine_state state)
{
    (void)context;
    (void)state;
    return EMULATOR_SESSION_MACHINE_ERROR;
}

static lib_bool pc_mapping(const emulator_product_machine *machine)
{
    static const emulator_session_machine_state expected[] = {
        [EMULATOR_MACHINE_STOPPED] = EMULATOR_SESSION_MACHINE_STOPPED,
        [EMULATOR_MACHINE_STARTING] = EMULATOR_SESSION_MACHINE_INIT,
        [EMULATOR_MACHINE_RUNNING] = EMULATOR_SESSION_MACHINE_RUNNING,
        [EMULATOR_MACHINE_PAUSED] = EMULATOR_SESSION_MACHINE_PAUSED,
        [EMULATOR_MACHINE_ERROR] = EMULATOR_SESSION_MACHINE_ERROR,
        [EMULATOR_MACHINE_RESET_COMPLETED] = EMULATOR_SESSION_MACHINE_RESET_COMPLETED
    };
    if (!machine->map_state || machine->state_context) return LIB_FALSE;
    for (lib_size i = 0; i < sizeof(expected) / sizeof(expected[0]); ++i)
        if (machine->map_state(machine->state_context, (emulator_machine_state)i) != expected[i])
            return LIB_FALSE;
    return LIB_TRUE;
}

lib_i32 emulator_product_run(const emulator_product_definition *definition)
{
    lib_status status;
    lib_i32 result;
    emulator_session_options session_options = {0};
    const kvm_session_options *kvm = &session_options.presentation.kvm;

    if (definition == LIB_NULL || !definition->configure || !definition->unconfigure) return 2;
    if (lib_text_compare(definition->build_timestamp, "fixture") != 0) return 1;
    if (!pc_mapping(&definition->machine)) return 1;
    received_banner = definition->banner;
    ++created;
    if (failure == 1u) {
        definition->machine.destroy(definition->machine.machine);
        return 1;
    }
    if (failure == 2u) return 1;
    fixture.live = LIB_TRUE;
    status = definition->configure(definition->context, (emulator_machine *)&fixture,
        &session_options);
    result = status != LIB_STATUS_OK || failure == 6u || !session_options.command.context ||
        !session_options.console_control || !kvm->window.keep_mouse_capture_on_unfocus ||
        kvm->window.content_policy != KVM_TYPES_WINDOW_CONTENT_ADAPTIVE ||
        kvm->display != KVM_TYPES_SESSION_WINDOW || !kvm->full_screen ||
        kvm->window.component.hotkeys.count != 1u || kvm->window.component.hotkeys.entries[0].key != 'W' ||
        kvm->console.hotkeys.count != 1u || kvm->console.hotkeys.entries[0].key != 'W' ? 1 : 0;
    if (disposed) return 2;
    definition->unconfigure(definition->context);
    fixture.live = LIB_FALSE;
    return disposed == 1u ? result : 2;
}

void ibmpc_product_command_dispose(ibmpc_product_command_context *command)
{ (void)command; ++disposed; }

lib_i32 main(void)
{
    const ibmpc_product_definition definition = {
        .name = "PC",
        .banner = "PC",
        .build_timestamp = "fixture",
        .machine = {.machine = &fixture, .bind = fixture_bind,
            .destroy = fixture_destroy, .map_state = app_mapping, .state_context = &fixture},
        .ui = {.console_control = LIB_TRUE, .kvm = {
            .window = {.keep_mouse_capture_on_unfocus = LIB_TRUE,
                .content_policy = KVM_TYPES_WINDOW_CONTENT_ADAPTIVE},
            .display = KVM_TYPES_SESSION_WINDOW, .full_screen = LIB_TRUE}},
        .configure_extensions = fixture_extensions
    };
    ibmpc_product_definition invalid = definition;
    lib_u32 index;

    invalid.banner = LIB_NULL;
    if (ibmpc_product_run(LIB_NULL) != 1 || ibmpc_product_run(&invalid) != 1) return 1;
    for (index = 0u; index <= 8u; ++index) {
        failure = index;
        fixture.live = LIB_FALSE;
        created = destroyed = disposed = title_calls = status_calls = 0u;
        extension_calls = provider_calls = 0u;
        received_banner = LIB_NULL;
        if (ibmpc_product_run(&definition) != (index == 0u ? 0 : 1)) return 2;
        if (created != 1u) return 3;
        if (destroyed != (index == 1u)) return 4;
        if (fixture.live) return 5;
        if (received_banner != definition.banner) return 6;
        if (disposed != (index != 1u && index != 2u) || extension_calls != disposed) return 7;
        if (provider_calls != (index == 5u ? 0u : extension_calls)) return 10;
        if (index == 7u && (title_calls != 1u || status_calls != 0u)) return 8;
        if (index == 8u && (title_calls != 1u || status_calls != 1u)) return 9;
    }
    invalid = definition;
    invalid.configure_extensions = LIB_NULL;
    failure = disposed = extension_calls = 0u;
    if (ibmpc_product_run(&invalid) != 0 || disposed != 1u || extension_calls) return 11;
    return 0;
}
lib_status emulator_product_monitor_format_window_titles(const char *name,
    char *out_running, lib_size running_capacity, char *out_paused,
    lib_size paused_capacity)
{
    ++title_calls;
    if (lib_text_compare(name, "PC") != 0 || out_running == LIB_NULL ||
        out_paused == LIB_NULL || running_capacity == 0u || paused_capacity == 0u)
        return LIB_STATUS_INVALID_ARGUMENT;
    if (failure == 7u) return LIB_STATUS_LIMIT_EXCEEDED;
    out_running[0] = out_paused[0] = '\0';
    return LIB_STATUS_OK;
}

lib_status emulator_product_monitor_format_window_status(const char *name,
    emulator_product_help_map hotkeys, char *out_text, lib_size capacity)
{
    ++status_calls;
    if (lib_text_compare(name, "PC") != 0 || out_text == LIB_NULL ||
        capacity == 0u || hotkeys.rows != &fixture_hotkey || hotkeys.count != 1u)
        return LIB_STATUS_INVALID_ARGUMENT;
    if (failure == 8u) return LIB_STATUS_LIMIT_EXCEEDED;
    out_text[0] = '\0';
    return LIB_STATUS_OK;
}
